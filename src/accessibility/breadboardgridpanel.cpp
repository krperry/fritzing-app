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

#include "breadboardgridpanel.h"

#include "announce.h"
#include "breadboardgridmodel.h"
#include "connectors/connectoritem.h"
#include "items/paletteitem.h"
#include "model/modelpart.h"
#include "sketch/sketchwidget.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTreeWidget>
#include <QUndoStack>
#include <QVBoxLayout>

#include <algorithm>

static constexpr int CellWidth = 46;
static constexpr int DetailsHeight = 90;

BreadboardGridView::BreadboardGridView(QWidget * parent) : QTableView(parent)
{
	setObjectName("breadboardGridView");
	setAccessibleName(tr("Breadboard grid"));
	setSelectionMode(QAbstractItemView::SingleSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setTabKeyNavigation(false);			// Tab leaves the grid
	setCornerButtonEnabled(false);
	horizontalHeader()->setDefaultSectionSize(CellWidth);
}

BreadboardGridModel * BreadboardGridView::grid() const
{
	return qobject_cast<BreadboardGridModel *>(model());
}

bool BreadboardGridView::event(QEvent * event)
{
	if (event->type() == QEvent::ShortcutOverride) {
		auto * keyEvent = static_cast<QKeyEvent *>(event);
		const bool plain = !(keyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier));
		// These would act on whatever is selected in the picture, which
		// someone using the grid cannot see. Keep them away from it.
		if (plain || keyEvent->matches(QKeySequence::Cut) || keyEvent->matches(QKeySequence::Delete)) {
			switch (keyEvent->key()) {
			case Qt::Key_F1: case Qt::Key_F6: case Qt::Key_Escape:
				break;
			default:
				event->accept();
				return true;
			}
		}
		if ((keyEvent->modifiers() & ~Qt::KeypadModifier) == Qt::AltModifier
			&& keyEvent->key() >= Qt::Key_Left && keyEvent->key() <= Qt::Key_Down) {
			event->accept();
			return true;
		}
		if (keyEvent->modifiers() == Qt::ControlModifier) {
			switch (keyEvent->key()) {
			case Qt::Key_G:
			case Qt::Key_D:		// duplicate
			case Qt::Key_V:		// paste
				event->accept();
				return true;
			default:
				break;
			}
		}
	}
	return QTableView::event(event);
}

void BreadboardGridView::keyPressEvent(QKeyEvent * event)
{
	if (grid() == nullptr) return;
	if (grid()->rowCount() == 0) {
		if (event->key() == Qt::Key_L) Q_EMIT partsListRequested();
		else if (event->key() < Qt::Key_Shift || event->key() > Qt::Key_ScrollLock) {
			Q_EMIT messageReady(tr("This sketch has no breadboard"));
		}
		return;
	}

	const Qt::KeyboardModifiers modifiers = event->modifiers() & ~Qt::KeypadModifier;
	if (modifiers == Qt::ControlModifier) {
		switch (event->key()) {
		case Qt::Key_G: goToHole(); return;
		case Qt::Key_Up: goToSection(-1); return;
		case Qt::Key_Down: goToSection(1); return;
		case Qt::Key_Left: goToUsedHole(-1); return;
		case Qt::Key_Right: goToUsedHole(1); return;
		case Qt::Key_D:
		case Qt::Key_V:
		case Qt::Key_X:
			Q_EMIT messageReady(tr("Nothing was changed. The grid is for reading only so far."));
			return;
		default: break;
		}
	}
	else if (modifiers == Qt::AltModifier) {
		switch (event->key()) {
		case Qt::Key_Left: goToNearestPart(0, -1); return;
		case Qt::Key_Right: goToNearestPart(0, 1); return;
		case Qt::Key_Up: goToNearestPart(-1, 0); return;
		case Qt::Key_Down: goToNearestPart(1, 0); return;
		default: break;
		}
	}
	else if (modifiers == Qt::NoModifier || modifiers == Qt::ShiftModifier) {
		switch (event->key()) {
		case Qt::Key_I: Q_EMIT messageReady(grid()->details(currentIndex())); return;
		case Qt::Key_C: Q_EMIT messageReady(grid()->connections(currentIndex())); return;
		case Qt::Key_L: Q_EMIT partsListRequested(); return;
		case Qt::Key_N: goToPart(modifiers == Qt::ShiftModifier ? -1 : 1); return;
		case Qt::Key_Delete:
		case Qt::Key_Backspace:
			Q_EMIT messageReady(tr("Nothing was changed. The grid is for reading only so far."));
			return;
		default: break;
		}
		// do not let letters start a search through the cells
		if (!event->text().isEmpty() && event->text().at(0).isPrint()) return;
	}
	QTableView::keyPressEvent(event);
}

void BreadboardGridView::focusInEvent(QFocusEvent * event)
{
	Q_EMIT gotFocus();
	QTableView::focusInEvent(event);
}

void BreadboardGridView::currentChanged(const QModelIndex & current, const QModelIndex & previous)
{
	// Set the extra words first: the base class tells the screen reader to
	// read the cell.
	if (grid() != nullptr && current.isValid()) {
		QStringList prefix;
		if (!m_requestedPrefix.isEmpty()) prefix << m_requestedPrefix;
		const BreadboardLayout & layout = grid()->layout();
		if (!previous.isValid() || layout.row(previous.row()).section != layout.row(current.row()).section) {
			prefix << layout.sectionName(current.row());
		}
		grid()->setSpokenPrefix(current, prefix.join(". "));
	}
	m_requestedPrefix.clear();
	QTableView::currentChanged(current, previous);
	Q_EMIT holeChanged(current);
}

void BreadboardGridView::goTo(const QModelIndex & index, const QString & spokenPrefix)
{
	if (!index.isValid()) return;
	if (index == currentIndex()) {
		// no change of cell, so nothing would be read
		const QString text = grid()->shortDescription(index);
		Q_EMIT messageReady(spokenPrefix.isEmpty() ? text : spokenPrefix + ". " + text);
		return;
	}
	m_requestedPrefix = spokenPrefix;
	setCurrentIndex(index);
	scrollTo(index);
}

void BreadboardGridView::goToHole()
{
	bool ok = false;
	const QString text = QInputDialog::getText(this, tr("Go to hole"), tr("Hole, such as E12:"), QLineEdit::Normal, QString(), &ok);
	if (!ok) return;

	int row = 0, column = 0;
	if (!grid()->layout().parseHoleName(text, row, column)) {
		Q_EMIT messageReady(tr("There is no hole called %1 on this breadboard.").arg(text.trimmed()));
		return;
	}
	goTo(grid()->index(row, column));
}

void BreadboardGridView::goToSection(int direction)
{
	const QModelIndex current = currentIndex();
	if (!current.isValid()) return;
	const int row = grid()->layout().nextSectionRow(current.row(), direction);
	if (row == current.row()) {
		Q_EMIT messageReady(direction < 0 ? tr("Top section") : tr("Bottom section"));
		return;
	}
	goTo(grid()->index(row, current.column()));
}

void BreadboardGridView::goToUsedHole(int direction)
{
	const QModelIndex current = currentIndex();
	if (!current.isValid()) return;
	for (int c = current.column() + direction; c >= 0 && c < grid()->columnCount(); c += direction) {
		const QModelIndex index = grid()->index(current.row(), c);
		if (grid()->isUsed(index)) {
			goTo(index);
			return;
		}
	}
	Q_EMIT messageReady(direction < 0 ? tr("No more used holes to the left in this row")
						: tr("No more used holes to the right in this row"));
}

void BreadboardGridView::goToPart(int direction)
{
	// each part once, at its first pin, going across the board
	QList<QPair<ItemBase *, QModelIndex>> parts;
	QList<ItemBase *> seen;
	for (int c = 0; c < grid()->columnCount(); c++) {
		for (int r = 0; r < grid()->rowCount(); r++) {
			const QModelIndex index = grid()->index(r, c);
			Q_FOREACH (ItemBase * part, grid()->partsAt(index)) {
				if (seen.contains(part)) continue;
				seen.append(part);
				parts.append({part, index});
			}
		}
	}
	if (parts.isEmpty()) {
		Q_EMIT messageReady(tr("There are no parts plugged into this breadboard"));
		return;
	}

	const QModelIndex current = currentIndex();
	int position = -1;
	if (m_currentPart != nullptr && grid()->partsAt(current).contains(m_currentPart)) {
		position = seen.indexOf(m_currentPart) + direction;
	}
	else {
		for (int i = 0; i < parts.count(); i++) {
			if (direction > 0 && parts.at(i).second.column() >= current.column()) { position = i; break; }
			if (direction < 0 && parts.at(i).second.column() <= current.column()) position = i;
		}
	}
	if (position < 0 || position >= parts.count()) {
		Q_EMIT messageReady(direction > 0 ? tr("No more parts to the right") : tr("No more parts to the left"));
		return;
	}

	arriveAtPart(parts.at(position).first, parts.at(position).second);
}

void BreadboardGridView::goToNearestPart(int rowStep, int columnStep)
{
	const QModelIndex current = currentIndex();
	if (!current.isValid()) return;

	const QList<ItemBase *> here = grid()->partsAt(current);
	ItemBase * nearest = nullptr;
	QModelIndex nearestIndex;
	int nearestDistance = 0;
	for (int r = 0; r < grid()->rowCount(); r++) {
		for (int c = 0; c < grid()->columnCount(); c++) {
			const int down = r - current.row();
			const int right = c - current.column();
			const int along = (down * rowStep) + (right * columnStep);
			if (along <= 0) continue;
			// prefer parts straight ahead to those off to one side
			const int across = qAbs(down * columnStep) + qAbs(right * rowStep);
			const int distance = along + (2 * across);
			if (nearest != nullptr && distance >= nearestDistance) continue;

			const QModelIndex index = grid()->index(r, c);
			Q_FOREACH (ItemBase * part, grid()->partsAt(index)) {
				if (here.contains(part)) continue;
				nearest = part;
				nearestIndex = index;
				nearestDistance = distance;
				break;
			}
		}
	}
	if (nearest == nullptr) {
		if (columnStep != 0) Q_EMIT messageReady(columnStep > 0 ? tr("No parts to the right") : tr("No parts to the left"));
		else Q_EMIT messageReady(rowStep > 0 ? tr("No parts below") : tr("No parts above"));
		return;
	}
	arriveAtPart(nearest, nearestIndex);
}

void BreadboardGridView::arriveAtPart(ItemBase * part, const QModelIndex & index)
{
	m_currentPart = part;
	goTo(index, tr("%1, %2", "part label, part title").arg(BreadboardGridModel::partName(m_currentPart), m_currentPart->title()));
}

//////////////////////////////////////////////

BreadboardGridPanel::BreadboardGridPanel(SketchWidget * sketch, QUndoStack * undoStack, QWidget * parent)
	: QWidget(parent), m_sketch(sketch)
{
	m_model = new BreadboardGridModel(this);

	auto * layout = new QHBoxLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	auto * left = new QVBoxLayout();
	layout->addLayout(left, 3);

	auto * boardLayout = new QHBoxLayout();
	m_boardLabel = new QLabel(tr("&Breadboard:"), this);
	m_boardBox = new QComboBox(this);
	m_boardBox->setAccessibleName(tr("Breadboard to explore"));
	m_boardLabel->setBuddy(m_boardBox);
	boardLayout->addWidget(m_boardLabel);
	boardLayout->addWidget(m_boardBox, 1);
	left->addLayout(boardLayout);

	m_view = new BreadboardGridView(this);
	m_view->setModel(m_model);
	left->addWidget(m_view, 1);

	m_details = new QPlainTextEdit(this);
	m_details->setAccessibleName(tr("Hole details"));
	m_details->setReadOnly(true);
	m_details->setTabChangesFocus(true);
	m_details->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
	m_details->setMaximumHeight(DetailsHeight);
	left->addWidget(m_details);

	m_parts = new QTreeWidget(this);
	m_parts->setAccessibleName(tr("Parts and pins"));
	m_parts->setHeaderLabel(tr("Parts and pins"));
	layout->addWidget(m_parts, 1);

	m_refreshTimer.setSingleShot(true);
	m_refreshTimer.setInterval(0);
	connect(&m_refreshTimer, &QTimer::timeout, this, [this]() { if (isVisible()) refresh(); });
	if (undoStack != nullptr) {
		connect(undoStack, &QUndoStack::indexChanged, this, [this]() { m_refreshTimer.start(); });
	}

	connect(m_view, &BreadboardGridView::gotFocus, this, &BreadboardGridPanel::refresh);
	connect(m_view, &BreadboardGridView::messageReady, this, &BreadboardGridPanel::showMessage);
	connect(m_view, &BreadboardGridView::holeChanged, this, &BreadboardGridPanel::showHole);
	connect(m_view, &BreadboardGridView::partsListRequested, this, [this]() {
		updateParts();
		if (m_parts->topLevelItemCount() == 0) {
			showMessage(tr("There are no parts in this sketch"));
			return;
		}
		if (m_parts->currentItem() == nullptr) m_parts->setCurrentItem(m_parts->topLevelItem(0));
		m_parts->setFocus(Qt::OtherFocusReason);
	});
	connect(m_parts, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem * item, int) { activatePart(item); });
	connect(m_boardBox, &QComboBox::currentIndexChanged, this, [this](int i) {
		if (i < 0 || i >= m_boards.count() || m_boards.at(i) == m_model->breadboard()) return;
		m_model->setBreadboard(m_boards.at(i));
		m_view->setCurrentIndex(m_model->firstHole());
	});
}

QWidget * BreadboardGridPanel::gridWidget() const { return m_view; }
QWidget * BreadboardGridPanel::partsWidget() const { return m_parts; }

void BreadboardGridPanel::focusGrid()
{
	refresh();
	m_view->setFocus(Qt::OtherFocusReason);
	if (m_model->rowCount() == 0) {
		showMessage(tr("This sketch has no breadboard"));
	}
}

void BreadboardGridPanel::showEvent(QShowEvent * event)
{
	QWidget::showEvent(event);
	refresh();
}

void BreadboardGridPanel::hideEvent(QHideEvent * event)
{
	if (m_sketch != nullptr) m_sketch->setKeyboardCursor(nullptr);
	QWidget::hideEvent(event);
}

void BreadboardGridPanel::refresh()
{
	updateBreadboards();
	updateParts();
}

QList<ItemBase *> BreadboardGridPanel::breadboards() const
{
	QList<ItemBase *> result;
	if (m_sketch == nullptr) return result;
	Q_FOREACH (QGraphicsItem * item, m_sketch->scene()->items()) {
		auto * part = dynamic_cast<PaletteItem *>(item);
		if (part != nullptr && part->itemType() == ModelPart::Breadboard) result.append(part);
	}
	std::sort(result.begin(), result.end(), [](ItemBase * a, ItemBase * b) { return a->id() < b->id(); });
	return result;
}

void BreadboardGridPanel::updateBreadboards()
{
	const QList<ItemBase *> found = breadboards();
	QList<QPointer<ItemBase>> boards;
	QStringList names;
	Q_FOREACH (ItemBase * board, found) {
		boards.append(board);
		names.append(tr("%1, %2", "part label, part title").arg(BreadboardGridModel::partName(board), board->title()));
	}

	const QModelIndex old = m_view->currentIndex();
	int current = found.indexOf(m_model->breadboard());
	const bool rebuild = (current < 0) || m_model->isStale();
	if (current < 0) current = 0;

	m_boards = boards;
	m_boardBox->blockSignals(true);
	m_boardBox->clear();
	m_boardBox->addItems(names);
	m_boardBox->setCurrentIndex(found.isEmpty() ? -1 : current);
	m_boardBox->blockSignals(false);
	m_boardLabel->setVisible(found.count() > 1);
	m_boardBox->setVisible(found.count() > 1);

	if (!rebuild) {
		m_model->contentsChanged();
		return;
	}
	if (found.isEmpty() && m_model->rowCount() == 0) return;

	const int row = old.row(), column = old.column();
	m_model->setBreadboard(found.isEmpty() ? nullptr : found.at(current));
	if (!old.isValid() || row < 0) {
		m_view->setCurrentIndex(m_model->firstHole());
	}
	else if (m_model->rowCount() > 0) {
		m_view->setCurrentIndex(m_model->index(qBound(0, row, m_model->rowCount() - 1), qBound(0, column, m_model->columnCount() - 1)));
	}
}

void BreadboardGridPanel::updateParts()
{
	if (m_sketch == nullptr) return;

	QList<ItemBase *> parts;
	Q_FOREACH (QGraphicsItem * item, m_sketch->scene()->items()) {
		auto * part = dynamic_cast<PaletteItem *>(item);
		if (part == nullptr || !part->isEverVisible() || part->cachedConnectorItems().isEmpty()) continue;
		if (part->itemType() == ModelPart::Breadboard || part->itemType() == ModelPart::Symbol) continue;
		parts.append(part);
	}
	std::sort(parts.begin(), parts.end(), [](ItemBase * a, ItemBase * b) {
		const int order = QString::localeAwareCompare(BreadboardGridModel::partName(a), BreadboardGridModel::partName(b));
		return order != 0 ? order < 0 : a->id() < b->id();
	});

	struct Pin { QString text; ConnectorItem * connector; };
	QList<QPair<QString, QList<Pin>>> contents;
	QStringList signature;
	Q_FOREACH (ItemBase * part, parts) {
		QList<Pin> pins;
		Q_FOREACH (ConnectorItem * connector, part->cachedConnectorItems()) {
			const QStringList attached = m_model->attachments(connector);
			pins.append({tr("%1: %2", "pin name, what it is connected to")
						 .arg(BreadboardGridModel::pinName(connector), attached.isEmpty() ? tr("not connected") : attached.join(", ")), connector});
		}
		const QString title = tr("%1, %2", "part label, part title").arg(BreadboardGridModel::partName(part), part->title());
		contents.append({title, pins});
		signature << QString::number(part->id()) + title;
		for (const Pin & pin : pins) signature << pin.text;
	}
	// rebuilding loses the user's place, so only do it when something changed
	if (signature == m_partsSignature) return;
	m_partsSignature = signature;

	m_parts->clear();
	for (const auto & part : contents) {
		auto * item = new QTreeWidgetItem(m_parts, QStringList(part.first));
		for (const Pin & pin : part.second) {
			auto * child = new QTreeWidgetItem(item, QStringList(pin.text));
			child->setData(0, Qt::UserRole, QVariant::fromValue(QPointer<QObject>(pin.connector)));
		}
	}
}

void BreadboardGridPanel::activatePart(QTreeWidgetItem * item)
{
	QList<QTreeWidgetItem *> pins;
	if (item->childCount() == 0) pins << item;
	for (int i = 0; i < item->childCount(); i++) pins << item->child(i);

	Q_FOREACH (QTreeWidgetItem * pin, pins) {
		auto * connector = qobject_cast<ConnectorItem *>(pin->data(0, Qt::UserRole).value<QPointer<QObject>>().data());
		if (connector == nullptr) continue;
		for (const QPointer<ConnectorItem> & other : connector->connectedToItems()) {
			const QModelIndex index = m_model->indexOf(other);
			if (!index.isValid()) continue;
			m_view->goTo(index);
			m_view->setFocus(Qt::OtherFocusReason);
			return;
		}
	}
	showMessage(tr("This is not plugged into the breadboard"));
}

void BreadboardGridPanel::showHole(const QModelIndex & index)
{
	m_details->setPlainText(m_model->details(index));
	if (m_sketch != nullptr) m_sketch->setKeyboardCursor(isVisible() ? m_model->connectorAt(index) : nullptr);
}

void BreadboardGridPanel::showMessage(const QString & message)
{
	m_details->setPlainText(message);
	QWidget * source = m_parts->hasFocus() ? static_cast<QWidget *>(m_parts) : m_view;
	Accessibility::announce(source, message);
}
