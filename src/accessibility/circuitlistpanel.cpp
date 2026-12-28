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

#include "circuitlistpanel.h"

#include "announce.h"
#include "circuitrows.h"
#include "sketch/pcbsketchwidget.h"

#include <QKeyEvent>
#include <QTreeWidgetItemIterator>
#include <QUndoStack>
#include <QVBoxLayout>

#include <memory>

static constexpr int KeyRole = Qt::UserRole;
static constexpr int NetRole = Qt::UserRole + 1;
static constexpr int OwnerRole = Qt::UserRole + 2;

CircuitTree::CircuitTree(QWidget * parent) : QTreeWidget(parent)
{
	setHeaderHidden(true);
	// The lines say where they are. A name here would be read as well.
	setProperty("noNameForScreenReaders", true);
}

static bool isDelete(const QKeyEvent * event)
{
	return event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace;
}

bool CircuitTree::event(QEvent * event)
{
	if (event->type() == QEvent::ShortcutOverride) {
		auto * key = static_cast<QKeyEvent *>(event);
		// Otherwise Delete would delete what is selected in the picture, and
		// letters could not be used to find a line.
		const bool typing = (key->modifiers() & ~(Qt::ShiftModifier | Qt::KeypadModifier)) == 0 && !key->text().isEmpty() && key->text().at(0).isPrint();
		if (typing || isDelete(key)) {
			event->accept();
			return true;
		}
	}
	return QTreeWidget::event(event);
}

void CircuitTree::keyPressEvent(QKeyEvent * event)
{
	if (isDelete(event)) return;
	if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
		if (currentItem() != nullptr) Q_EMIT chosen(currentItem());
		return;
	}
	QTreeWidget::keyPressEvent(event);
}

CircuitListPanel::CircuitListPanel(SketchWidget * breadboard, QUndoStack * undoStack, QWidget * parent)
	: QWidget(parent), m_breadboard(breadboard)
{
	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	m_tree = new CircuitTree(this);
	layout->addWidget(m_tree);

	m_refreshTimer.setSingleShot(true);
	m_refreshTimer.setInterval(0);
	connect(&m_refreshTimer, &QTimer::timeout, this, [this]() { if (isVisible()) refresh(); });
	if (undoStack != nullptr) connect(undoStack, &QUndoStack::indexChanged, this, [this]() { m_refreshTimer.start(); });
	connect(m_tree, &CircuitTree::chosen, this, &CircuitListPanel::choose);
	connect(m_tree, &QTreeWidget::currentItemChanged, this, &CircuitListPanel::clearSpoken);
}

void CircuitListPanel::showEvent(QShowEvent * event)
{
	QWidget::showEvent(event);
	refresh();
}

void CircuitListPanel::setView(PCBSketchWidget * view)
{
	if (m_view == view) return;
	m_view = view;
	if (isVisible()) refresh();
}

void CircuitListPanel::focusList()
{
	refresh();
	m_tree->setFocus(Qt::ShortcutFocusReason);
}

static QString signatureOf(const QList<CircuitRow> & rows)
{
	QString result;
	for (const CircuitRow & row : rows) result += row.key + '\t' + row.text + '\t' + QString::number(row.net) + "\n(" + signatureOf(row.rows) + ')';
	return result;
}

void CircuitListPanel::refresh()
{
	if (m_view == nullptr) return;
	const CircuitRows circuit(m_view, m_breadboard);
	const QList<CircuitRow> rows = m_view->viewID() == ViewLayer::PCBView ? circuit.pcb() : circuit.schematic();
	// rebuilding loses the user's place, so only do it when something changed
	const QString signature = signatureOf(rows);
	if (signature == m_signature) return;
	m_signature = signature;
	fill(rows);
}

static void addRows(QTreeWidgetItem * parent, const QList<CircuitRow> & rows)
{
	for (const CircuitRow & row : rows) {
		auto * item = new QTreeWidgetItem(parent, QStringList(row.text));
		item->setData(0, KeyRole, row.key);
		item->setData(0, NetRole, row.net);
		item->setData(0, OwnerRole, row.owner);
		addRows(item, row.rows);
	}
}

CircuitListPanel::Place CircuitListPanel::placeNow() const
{
	Place place;
	for (QTreeWidgetItem * item = m_tree->currentItem(); item != nullptr; item = item->parent()) place.path << item->data(0, KeyRole).toString();
	for (QTreeWidgetItemIterator it(m_tree); *it != nullptr; ++it) {
		if ((*it)->isExpanded()) place.open.insert((*it)->data(0, KeyRole).toString());
	}
	return place;
}

void CircuitListPanel::fill(const QList<CircuitRow> & rows)
{
	if (m_shown != m_view) m_places.insert(m_shown, placeNow());
	const Place place = (m_shown == m_view) ? placeNow() : m_places.value(m_view);
	m_shown = m_view;

	// tell the screen reader only about the line it ends on
	std::unique_ptr<Accessibility::QuietFocusMove> quiet;
	if (m_tree->hasFocus()) quiet = std::make_unique<Accessibility::QuietFocusMove>();
	m_spoken = nullptr;
	m_tree->clear();
	addRows(m_tree->invisibleRootItem(), rows);

	QHash<QString, QTreeWidgetItem *> found;
	for (QTreeWidgetItemIterator it(m_tree); *it != nullptr; ++it) {
		const QString key = (*it)->data(0, KeyRole).toString();
		found.insert(key, *it);
		if (place.open.contains(key)) (*it)->setExpanded(true);
	}
	QTreeWidgetItem * current = m_tree->topLevelItem(0);
	Q_FOREACH (const QString & key, place.path) {
		if (!found.contains(key)) continue;
		current = found.value(key);
		break;
	}
	m_tree->setCurrentItem(current);
}

void CircuitListPanel::choose(QTreeWidgetItem * item)
{
	if (item->childCount() > 0) {
		item->setExpanded(!item->isExpanded());
		return;
	}
	const int net = item->data(0, NetRole).toInt();
	if (net < 0) return;

	// the pins of the parts come before the list of connections
	QList<QTreeWidgetItem *> pins;
	for (QTreeWidgetItemIterator it(m_tree); *it != nullptr; ++it) {
		if ((*it)->data(0, NetRole).toInt() == net && !(*it)->data(0, OwnerRole).toString().isEmpty()) pins << *it;
	}
	if (pins.isEmpty()) return;
	int next = 0;
	if (pins.contains(item)) next = (pins.indexOf(item) + 1) % pins.count();
	else {
		// from the list of connections to the same pin in its part
		const QString key = item->data(0, KeyRole).toString();
		for (int i = 0; i < pins.count(); i++) {
			if (key.endsWith(" " + pins.at(i)->data(0, KeyRole).toString())) next = i;
		}
	}
	Accessibility::QuietFocusMove quiet;
	QTreeWidgetItem * pin = pins.at(next);
	m_tree->setCurrentItem(pin);		// also opens its part
	sayBefore(pin, pin->data(0, OwnerRole).toString());
}

void CircuitListPanel::setArrival(const QString & arrival)
{
	if (m_tree->currentItem() == nullptr) return;
	Accessibility::untilFocusLeaves(m_tree, [this]() { clearSpoken(); });		// first, as it ends an earlier one
	sayBefore(m_tree->currentItem(), arrival);
}

void CircuitListPanel::sayBefore(QTreeWidgetItem * item, const QString & words)
{
	clearSpoken();
	m_spoken = item;
	item->setData(0, Qt::AccessibleTextRole, tr("%1. %2", "words to say first, line of the list").arg(words, item->text(0)));
}

void CircuitListPanel::clearSpoken()
{
	if (m_spoken == nullptr) return;
	QTreeWidgetItem * item = m_spoken;
	m_spoken = nullptr;
	item->setData(0, Qt::AccessibleTextRole, QVariant());
}
