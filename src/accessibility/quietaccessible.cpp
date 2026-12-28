/*******************************************************************

Part of the Fritzing project - http://fritzing.org
Copyright (c) 2026 Fritzing

Fritzing is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Fritzing is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Fritzing.  If not, see <http://www.gnu.org/licenses/>.

********************************************************************/

#include "quietaccessible.h"

#include "announce.h"

#include "breadboardgridpanel.h"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QDockWidget>
#include <QHash>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QTimer>
#include <QMenu>
#include <QApplication>
#include <QPointer>
#include <QRegularExpression>
#include <QTabBar>

#include <memory>

static const char * Quiet = "quietForScreenReaders";
static const char * EnteredRow = "enteredRow";		// 1 is the first

namespace {

/**
 * What is selected in a list or grid. An item asks for this to say which list
 * it is in. NVDA reads nothing at all if there is no answer.
 */
class SelectionAccessible : public QAccessibleSelectionInterface
{
public:
	int selectedItemCount() const override { return int(selectedItems().count()); }
	bool selectAll() override { return false; }
	bool unselect(QAccessibleInterface *) override { return false; }
	bool clear() override { return false; }
};

/** One hole, or a heading if the row or the column is -1. */
class HoleAccessible : public QAccessibleInterface
{
public:
	HoleAccessible(QTableView * view, int row, int column) : m_view(view), m_row(row), m_column(column) { }

	bool isValid() const override
	{
		return m_view != nullptr && m_view->model() != nullptr
			&& m_row < m_view->model()->rowCount() && m_column < m_view->model()->columnCount();
	}
	QObject * object() const override { return nullptr; }
	QWindow * window() const override { return isValid() ? m_view->window()->windowHandle() : nullptr; }
	QAccessibleInterface * parent() const override { return QAccessible::queryAccessibleInterface(m_view); }
	int childCount() const override { return 0; }
	QAccessibleInterface * child(int) const override { return nullptr; }
	QAccessibleInterface * childAt(int, int) const override { return nullptr; }
	int indexOfChild(const QAccessibleInterface *) const override { return -1; }
	void setText(QAccessible::Text, const QString &) override { }
	QAccessible::Role role() const override { return isHeading() ? QAccessible::StaticText : QAccessible::ListItem; }

	QString text(QAccessible::Text type) const override
	{
		if (type != QAccessible::Name || !isValid()) return QString();
		if (!isHeading()) return m_view->model()->data(index(), Qt::AccessibleTextRole).toString();
		if (m_column >= 0) return m_view->model()->headerData(m_column, Qt::Horizontal).toString();
		return (m_row >= 0) ? m_view->model()->headerData(m_row, Qt::Vertical).toString() : QString();
	}

	QRect rect() const override
	{
		if (!isValid() || isHeading()) return QRect();
		const QRect cell = m_view->visualRect(index());
		return QRect(m_view->viewport()->mapToGlobal(cell.topLeft()), cell.size());
	}

	QAccessible::State state() const override
	{
		QAccessible::State state;
		if (!isValid()) {
			state.invalid = true;
			return state;
		}
		if (isHeading()) return state;
		state.focusable = true;
		state.selectable = true;
		state.selected = m_view->selectionModel()->isSelected(index());
		state.focused = m_view->hasFocus() && m_view->currentIndex() == index();
		state.offscreen = !m_view->viewport()->rect().intersects(m_view->visualRect(index()));
		return state;
	}

	int row() const { return m_row; }
	int column() const { return m_column; }

private:
	bool isHeading() const { return m_row < 0 || m_column < 0; }
	QModelIndex index() const { return m_view->model()->index(m_row, m_column); }

	QPointer<QTableView> m_view;
	int m_row;
	int m_column;
};

class GridViewAccessible : public QAccessibleWidget, public SelectionAccessible
{
public:
	explicit GridViewAccessible(QTableView * view) : QAccessibleWidget(view, QAccessible::Pane) { }

	~GridViewAccessible() override
	{
		for (QAccessible::Id id : std::as_const(m_holes)) QAccessible::deleteAccessibleInterface(id);
	}

	QString text(QAccessible::Text type) const override
	{
		// the hole says enough; without one, there is only the name of the grid
		if (type == QAccessible::Name && view()->currentIndex().isValid()) return QString();
		return QAccessibleWidget::text(type);
	}

	// Numbered as QTableView does in its events: row by row, headings included.
	int childCount() const override
	{
		return (rows() == 0) ? 0 : (rows() + 1) * (columns() + 1);
	}

	QAccessibleInterface * child(int i) const override
	{
		if (i < 0 || i >= childCount()) return nullptr;
		return hole(i / (columns() + 1) - 1, i % (columns() + 1) - 1);
	}

	int indexOfChild(const QAccessibleInterface * child) const override
	{
		const auto * cell = dynamic_cast<const HoleAccessible *>(child);
		if (cell == nullptr || !cell->isValid()) return -1;
		return (cell->row() + 1) * (columns() + 1) + cell->column() + 1;
	}

	QAccessibleInterface * childAt(int x, int y) const override
	{
		const QModelIndex index = view()->indexAt(view()->viewport()->mapFromGlobal(QPoint(x, y)));
		return index.isValid() ? hole(index.row(), index.column()) : nullptr;
	}

	QAccessibleInterface * focusChild() const override
	{
		const QModelIndex index = view()->currentIndex();
		return (view()->hasFocus() && index.isValid()) ? hole(index.row(), index.column()) : nullptr;
	}

	void * interface_cast(QAccessible::InterfaceType type) override
	{
		if (type == QAccessible::SelectionInterface) return static_cast<QAccessibleSelectionInterface *>(this);
		return QAccessibleWidget::interface_cast(type);
	}

	QList<QAccessibleInterface *> selectedItems() const override
	{
		QList<QAccessibleInterface *> result;
		if (view()->selectionModel() == nullptr) return result;
		Q_FOREACH (const QModelIndex & index, view()->selectionModel()->selectedIndexes()) result << hole(index.row(), index.column());
		return result;
	}

	bool select(QAccessibleInterface * item) override
	{
		const auto * cell = dynamic_cast<const HoleAccessible *>(item);
		if (cell == nullptr || !cell->isValid() || cell->row() < 0 || cell->column() < 0) return false;
		view()->setCurrentIndex(view()->model()->index(cell->row(), cell->column()));
		return true;
	}

private:
	QTableView * view() const { return static_cast<QTableView *>(widget()); }
	int rows() const { return (view()->model() != nullptr) ? view()->model()->rowCount() : 0; }
	int columns() const { return (view()->model() != nullptr) ? view()->model()->columnCount() : 0; }

	QAccessibleInterface * hole(int row, int column) const
	{
		const QPair<int, int> key(row, column);
		if (!m_holes.contains(key)) m_holes.insert(key, QAccessible::registerAccessibleInterface(new HoleAccessible(view(), row, column)));
		return QAccessible::accessibleInterface(m_holes.value(key));
	}

	mutable QHash<QPair<int, int>, QAccessible::Id> m_holes;
};

class QuietDockAccessible : public QAccessibleWidget
{
public:
	explicit QuietDockAccessible(QDockWidget * dock) : QAccessibleWidget(dock, QAccessible::Pane) { }

	// JAWS reads the main window's title for a window without a name, but
	// nothing for a pane without one.
	QAccessible::Role role() const override
	{
		return static_cast<QDockWidget *>(widget())->isFloating() ? QAccessible::Window : QAccessible::Pane;
	}

	QString text(QAccessible::Text type) const override
	{
		// a floating dock is a window, and needs its title
		const bool floating = static_cast<QDockWidget *>(widget())->isFloating();
		if (type == QAccessible::Name) return floating ? widget()->windowTitle() : QString();
		return QAccessibleWidget::text(type);
	}
};

/** One tab of a quiet tab bar. */
class TabAccessible : public QAccessibleInterface, public QAccessibleActionInterface
{
public:
	TabAccessible(QTabBar * bar, int index) : m_bar(bar), m_index(index) { }

	bool isValid() const override { return m_bar != nullptr && m_index < m_bar->count(); }
	QObject * object() const override { return nullptr; }
	QWindow * window() const override { return isValid() ? m_bar->window()->windowHandle() : nullptr; }
	QAccessibleInterface * parent() const override { return QAccessible::queryAccessibleInterface(m_bar); }
	int childCount() const override { return 0; }
	QAccessibleInterface * child(int) const override { return nullptr; }
	QAccessibleInterface * childAt(int, int) const override { return nullptr; }
	int indexOfChild(const QAccessibleInterface *) const override { return -1; }
	void setText(QAccessible::Text, const QString &) override { }
	QAccessible::Role role() const override { return QAccessible::PageTab; }
	int index() const { return m_index; }

	QString text(QAccessible::Text type) const override
	{
		if (type != QAccessible::Name || !isValid()) return QString();
		const QString name = m_bar->accessibleTabName(m_index);
		// the main tabs have spaces added, to place the text
		return name.isEmpty() ? m_bar->tabText(m_index).trimmed() : name;
	}

	QRect rect() const override
	{
		if (!isValid()) return QRect();
		const QRect tab = m_bar->tabRect(m_index);
		return QRect(m_bar->mapToGlobal(tab.topLeft()), tab.size());
	}

	QAccessible::State state() const override
	{
		QAccessible::State state;
		if (!isValid()) {
			state.invalid = true;
			return state;
		}
		const bool current = m_bar->currentIndex() == m_index;
		state.focusable = true;
		state.selectable = true;
		state.selected = current;
		state.focused = current && m_bar->hasFocus();
		state.disabled = !m_bar->isTabEnabled(m_index);
		return state;
	}

	void * interface_cast(QAccessible::InterfaceType type) override
	{
		return (type == QAccessible::ActionInterface) ? static_cast<QAccessibleActionInterface *>(this) : nullptr;
	}
	QStringList actionNames() const override { return QStringList(pressAction()); }
	QStringList keyBindingsForAction(const QString &) const override { return QStringList(); }
	void doAction(const QString & name) override
	{
		if (name == pressAction() && isValid()) m_bar->setCurrentIndex(m_index);
	}

private:
	QPointer<QTabBar> m_bar;
	int m_index;
};

class TabBarAccessible : public QAccessibleWidget, public SelectionAccessible
{
public:
	explicit TabBarAccessible(QTabBar * bar) : QAccessibleWidget(bar, QAccessible::Pane) { }

	~TabBarAccessible() override
	{
		for (QAccessible::Id id : std::as_const(m_tabs)) QAccessible::deleteAccessibleInterface(id);
	}

	QString text(QAccessible::Text type) const override
	{
		return (type == QAccessible::Name) ? QString() : QAccessibleWidget::text(type);
	}
	int childCount() const override { return bar()->count(); }
	QAccessibleInterface * child(int i) const override
	{
		if (i < 0 || i >= childCount()) return nullptr;
		if (!m_tabs.contains(i)) m_tabs.insert(i, QAccessible::registerAccessibleInterface(new TabAccessible(bar(), i)));
		return QAccessible::accessibleInterface(m_tabs.value(i));
	}
	int indexOfChild(const QAccessibleInterface * child) const override
	{
		const auto * tab = dynamic_cast<const TabAccessible *>(child);
		return (tab != nullptr) ? tab->index() : -1;
	}
	QAccessibleInterface * childAt(int x, int y) const override { return child(bar()->tabAt(bar()->mapFromGlobal(QPoint(x, y)))); }
	QAccessibleInterface * focusChild() const override { return bar()->hasFocus() ? child(bar()->currentIndex()) : nullptr; }

	// without this, Qt says that a tab is selected only while it has the focus
	void * interface_cast(QAccessible::InterfaceType type) override
	{
		if (type == QAccessible::SelectionInterface) return static_cast<QAccessibleSelectionInterface *>(this);
		return QAccessibleWidget::interface_cast(type);
	}

	QList<QAccessibleInterface *> selectedItems() const override
	{
		QAccessibleInterface * current = child(bar()->currentIndex());
		return (current != nullptr) ? QList<QAccessibleInterface *>({current}) : QList<QAccessibleInterface *>();
	}

	bool select(QAccessibleInterface * item) override
	{
		const int index = indexOfChild(item);
		if (index < 0 || !bar()->isTabEnabled(index)) return false;
		bar()->setCurrentIndex(index);
		return true;
	}

private:
	QTabBar * bar() const { return static_cast<QTabBar *>(widget()); }

	mutable QHash<int, QAccessible::Id> m_tabs;
};

class ItemAccessible : public QAccessibleInterface
{
public:
	ItemAccessible(QListWidget * list, int row) : m_list(list), m_row(row) { }

	bool isValid() const override { return m_list != nullptr && m_row < m_list->count(); }
	QObject * object() const override { return nullptr; }
	QWindow * window() const override { return isValid() ? m_list->window()->windowHandle() : nullptr; }
	QAccessibleInterface * parent() const override { return QAccessible::queryAccessibleInterface(m_list); }
	int childCount() const override { return 0; }
	QAccessibleInterface * child(int) const override { return nullptr; }
	QAccessibleInterface * childAt(int, int) const override { return nullptr; }
	int indexOfChild(const QAccessibleInterface *) const override { return -1; }
	void setText(QAccessible::Text, const QString &) override { }
	QAccessible::Role role() const override { return QAccessible::ListItem; }
	int row() const { return m_row; }

	QString text(QAccessible::Text type) const override
	{
		if (!isValid()) return QString();
		const QListWidgetItem * item = m_list->item(m_row);
		if (type == QAccessible::Description) return item->data(Qt::AccessibleDescriptionRole).toString();
		if (type != QAccessible::Name) return QString();
		QString name = item->data(Qt::AccessibleTextRole).toString();
		if (name.isEmpty()) name = item->text();
		if (m_row + 1 != m_list->property(EnteredRow).toInt()) return name;
		return QObject::tr("%1 list. %2", "name of a list, its current item").arg(m_list->accessibleName(), name);
	}

	QRect rect() const override
	{
		if (!isValid()) return QRect();
		const QRect item = m_list->visualItemRect(m_list->item(m_row));
		return QRect(m_list->viewport()->mapToGlobal(item.topLeft()), item.size());
	}

	QAccessible::State state() const override
	{
		QAccessible::State state;
		if (!isValid()) {
			state.invalid = true;
			return state;
		}
		state.focusable = true;
		state.selectable = true;
		state.selected = m_list->item(m_row)->isSelected();
		state.focused = m_list->hasFocus() && m_list->currentRow() == m_row;
		state.offscreen = !m_list->viewport()->rect().intersects(m_list->visualItemRect(m_list->item(m_row)));
		return state;
	}

private:
	QPointer<QListWidget> m_list;
	int m_row;
};

class ListAccessible : public QAccessibleWidget, public SelectionAccessible
{
public:
	explicit ListAccessible(QListWidget * list) : QAccessibleWidget(list, QAccessible::Pane) { }

	~ListAccessible() override
	{
		for (QAccessible::Id id : std::as_const(m_items)) QAccessible::deleteAccessibleInterface(id);
	}

	QString text(QAccessible::Text type) const override
	{
		// an empty list has no item to say it
		if (type == QAccessible::Name && list()->currentRow() >= 0) return QString();
		return QAccessibleWidget::text(type);
	}
	int childCount() const override { return list()->count(); }
	QAccessibleInterface * child(int i) const override
	{
		if (i < 0 || i >= childCount()) return nullptr;
		if (!m_items.contains(i)) m_items.insert(i, QAccessible::registerAccessibleInterface(new ItemAccessible(list(), i)));
		return QAccessible::accessibleInterface(m_items.value(i));
	}
	int indexOfChild(const QAccessibleInterface * child) const override
	{
		const auto * item = dynamic_cast<const ItemAccessible *>(child);
		return (item != nullptr) ? item->row() : -1;
	}
	QAccessibleInterface * childAt(int x, int y) const override
	{
		return child(list()->indexAt(list()->viewport()->mapFromGlobal(QPoint(x, y))).row());
	}
	QAccessibleInterface * focusChild() const override { return list()->hasFocus() ? child(list()->currentRow()) : nullptr; }

	void * interface_cast(QAccessible::InterfaceType type) override
	{
		if (type == QAccessible::SelectionInterface) return static_cast<QAccessibleSelectionInterface *>(this);
		return QAccessibleWidget::interface_cast(type);
	}

	QList<QAccessibleInterface *> selectedItems() const override
	{
		QList<QAccessibleInterface *> result;
		Q_FOREACH (const QListWidgetItem * item, list()->selectedItems()) result << child(list()->row(item));
		return result;
	}

	bool select(QAccessibleInterface * item) override
	{
		const int row = indexOfChild(item);
		if (row < 0 || row >= list()->count()) return false;
		list()->setCurrentRow(row);
		return true;
	}

private:
	QListWidget * list() const { return static_cast<QListWidget *>(widget()); }

	mutable QHash<int, QAccessible::Id> m_items;
};

/** Remembers the item that the focus came to, until it goes to another. */
class ListWatcher : public QObject
{
public:
	using QObject::QObject;

	bool eventFilter(QObject * object, QEvent * event) override
	{
		if (event->type() == QEvent::FocusIn) object->setProperty(EnteredRow, static_cast<QListWidget *>(object)->currentRow() + 1);
		if (event->type() == QEvent::FocusOut) object->setProperty(EnteredRow, 0);
		return QObject::eventFilter(object, event);
	}
};

/**
 * When a menu closes, the focus goes back to where it was, and a command can
 * then open a dialog that takes it. Only the place it ends up is read.
 */
class MenuWatcher : public QObject
{
public:
	explicit MenuWatcher(QObject * parent) : QObject(parent)
	{
		m_timer.setInterval(CheckInterval);
		connect(&m_timer, &QTimer::timeout, this, &MenuWatcher::check);
		qApp->installEventFilter(this);
	}

	bool eventFilter(QObject * object, QEvent * event) override
	{
		if ((event->type() == QEvent::Hide || event->type() == QEvent::Show) && qobject_cast<QMenu *>(object) != nullptr) {
			if (event->type() == QEvent::Show) {
				// going from one menu to the next, which reads itself
				if (m_quiet != nullptr) m_quiet->cancel();
				finish();
			}
			else if (m_quiet == nullptr && !inOtherMenu(object) && Accessibility::screenReaderRunning()) {
				m_quiet = std::make_unique<Accessibility::QuietFocusMove>();
				m_checks = 0;
				m_timer.start();
			}
		}
		return QObject::eventFilter(object, event);
	}

private:
	static constexpr int CheckInterval = 50;		// ms
	static constexpr int MostChecks = 20;

	static bool inOtherMenu(QObject * menu)
	{
		QWidget * popup = QApplication::activePopupWidget();
		return popup != nullptr && popup != menu && qobject_cast<QMenu *>(popup) != nullptr;
	}

	void check()
	{
		// a dialog gets the focus a moment after it is shown
		QWidget * dialog = QApplication::activeModalWidget();
		QWidget * focused = QApplication::focusWidget();
		const bool waiting = dialog != nullptr && (focused == nullptr || focused->window() != dialog);
		if (!waiting || ++m_checks >= MostChecks) finish();
	}

	void finish()
	{
		m_timer.stop();
		m_quiet.reset();
	}

	QTimer m_timer;
	std::unique_ptr<Accessibility::QuietFocusMove> m_quiet;
	int m_checks = 0;
};

QString linkOf(const QLabel * label)
{
	static const QRegularExpression finder("<a href='([^']*)'");
	return finder.match(label->text()).captured(1);
}

/** Presses a link from the keyboard. */
class LinkKeys : public QObject
{
public:
	using QObject::QObject;

	bool eventFilter(QObject * object, QEvent * event) override
	{
		if (event->type() == QEvent::KeyPress) {
			const int key = static_cast<QKeyEvent *>(event)->key();
			if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
				auto * label = static_cast<QLabel *>(object);
				Q_EMIT label->linkActivated(linkOf(label));
				return true;
			}
		}
		return QObject::eventFilter(object, event);
	}
};

class LinkAccessible : public QAccessibleWidget
{
public:
	explicit LinkAccessible(QLabel * label) : QAccessibleWidget(label, QAccessible::Button) { }

	QString text(QAccessible::Text type) const override
	{
		if (type != QAccessible::Name || !widget()->accessibleName().isEmpty()) return QAccessibleWidget::text(type);
		static const QRegularExpression tags("<[^>]*>");
		return label()->text().remove(tags).trimmed();
	}
	QStringList actionNames() const override { return QStringList(pressAction()); }
	void doAction(const QString & name) override
	{
		if (name == pressAction()) Q_EMIT label()->linkActivated(linkOf(label()));
	}

private:
	QLabel * label() const { return static_cast<QLabel *>(widget()); }
};

QAccessibleInterface * create(const QString &, QObject * object)
{
	if (auto * view = qobject_cast<BreadboardGridView *>(object)) return new GridViewAccessible(view);
	if (!object->property(Quiet).toBool()) return nullptr;
	if (auto * dock = qobject_cast<QDockWidget *>(object)) return new QuietDockAccessible(dock);
	if (auto * bar = qobject_cast<QTabBar *>(object)) return new TabBarAccessible(bar);
	if (auto * label = qobject_cast<QLabel *>(object)) return new LinkAccessible(label);
	if (auto * list = qobject_cast<QListWidget *>(object)) return new ListAccessible(list);
	return nullptr;
}

}

void QuietAccessible::install()
{
	static bool installed = false;
	if (!installed) {
		QAccessible::installFactory(create);
		new MenuWatcher(qApp);
	}
	installed = true;
}

static void mark(QWidget * widget)
{
	QuietAccessible::install();
	// A running screen reader may have asked about it already. Forget that
	// answer, so that the next one comes from here.
	if (QAccessibleInterface * old = QAccessible::queryAccessibleInterface(widget)) {
		QAccessible::deleteAccessibleInterface(QAccessible::uniqueId(old));
	}
	widget->setProperty(Quiet, true);
}

void QuietAccessible::makeQuiet(QDockWidget * dock) { mark(dock); }

void QuietAccessible::makeQuiet(QTabBar * bar) { mark(bar); }

void QuietAccessible::makeQuiet(QListWidget * list)
{
	mark(list);
	list->installEventFilter(new ListWatcher(list));
	QObject::connect(list->selectionModel(), &QItemSelectionModel::currentChanged, list, [list]() { list->setProperty(EnteredRow, 0); });
}

void QuietAccessible::makeButton(QLabel * link, const QString & name)
{
	mark(link);
	link->setFocusPolicy(Qt::TabFocus);
	if (!name.isEmpty()) link->setAccessibleName(name);
	link->installEventFilter(new LinkKeys(link));
}
