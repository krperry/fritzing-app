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
#include "quietaccessible.h"
#include "insidedialog.h"
#include "breadboardgridmodel.h"
#include "circuittext.h"
#include "circuittextdialog.h"
#include "partchooserdialog.h"
#include "pcbtext.h"
#include "speechsettings.h"
#include "tone.h"
#include "connectors/connectoritem.h"
#include "items/paletteitem.h"
#include "items/wire.h"
#include "model/modelpart.h"
#include "simulation/simulator.h"
#include "timedreadings.h"
#include "timedreadingsdialog.h"
#include "sketch/sketchwidget.h"

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSet>
#include <QSettings>
#include <QTransform>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include <QUndoStack>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

static constexpr int CellWidth = 46;
static constexpr int DetailsHeight = 90;
static constexpr int MaxPinsSpoken = 4;
static constexpr double SamePosition = 1;		// scene units
// while a run over time plays; people listen at different speeds, so this is a guess
static constexpr int WordTime = 300;		// ms
static constexpr int ShortestMessage = 1000;
// as they are in the part files, so not translated
static const QString SwitchStatus = "switch status", SwitchPressed = "Pressed", SwitchReleased = "Released";
static const QString KnobStatus = "knob status";
static constexpr int DeleteDelay = 250;		// ms, longer than the undo stack takes to delete

BreadboardGridView::BreadboardGridView(QWidget * parent) : QTableView(parent)
{
	QuietAccessible::install();
	setObjectName("breadboardGridView");
	setArrival(QString());
	setSelectionMode(QAbstractItemView::SingleSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setTabKeyNavigation(false);			// Tab leaves the grid
	setCornerButtonEnabled(false);
	horizontalHeader()->setDefaultSectionSize(CellWidth);
	if (auto * corner = findChild<QAbstractButton *>()) corner->setAccessibleName(tr("Select all holes"));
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
			case Qt::Key_F1: case Qt::Key_F6:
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
		else if (event->key() == Qt::Key_P) Q_EMIT placeRequested();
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
			Q_EMIT messageReady(tr("Nothing was changed. Cut, paste and duplicate do not work in the grid."));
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
		case Qt::Key_P: Q_EMIT placeRequested(); return;
		case Qt::Key_M: Q_EMIT moveRequested(); return;
		case Qt::Key_R: Q_EMIT rotateRequested(); return;
		case Qt::Key_B: Q_EMIT bendLegsRequested(); return;
		case Qt::Key_O: Q_EMIT besideRequested(); return;
		case Qt::Key_W: Q_EMIT wireRequested(); return;
		case Qt::Key_K: Q_EMIT colorRequested(); return;
		case Qt::Key_T:
			if (event->modifiers() & Qt::ShiftModifier) Q_EMIT pcbReportRequested();
			else Q_EMIT reportRequested();
			return;
		case Qt::Key_S: Q_EMIT stepRequested(modifiers == Qt::ShiftModifier ? -1 : 1); return;
		case Qt::Key_E: Q_EMIT editRequested(); return;
		case Qt::Key_X:
			if (modifiers == Qt::ShiftModifier) Q_EMIT timedRunRequested();
			else Q_EMIT simulatorRequested();
			return;
		case Qt::Key_Space: Q_EMIT pauseRequested(); return;
		case Qt::Key_Period: Q_EMIT timeStepRequested(1); return;
		case Qt::Key_Comma: Q_EMIT timeStepRequested(-1); return;
		case Qt::Key_J: Q_EMIT switchRequested(modifiers == Qt::ShiftModifier ? -1 : 1); return;
		case Qt::Key_H: Q_EMIT historyRequested(); return;
		case Qt::Key_Q: Q_EMIT resultsRequested(); return;
		case Qt::Key_V: Q_EMIT readingRequested(); return;
		case Qt::Key_U: Q_EMIT useRequested(); return;
		case Qt::Key_Return:
		case Qt::Key_Enter: Q_EMIT confirmRequested(); return;
		case Qt::Key_Escape: Q_EMIT cancelRequested(); return;
		case Qt::Key_Delete:
		case Qt::Key_Backspace: Q_EMIT deleteRequested(); return;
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

void BreadboardGridView::focusOutEvent(QFocusEvent * event)
{
	setArrival(QString());
	// the user knows this hole, so coming back to it is read in few words
	if (grid() != nullptr) grid()->setKnownHole(currentIndex());
	QTableView::focusOutEvent(event);
}

void BreadboardGridView::setArrival(const QString & arrival)
{
	const bool hasHole = grid() != nullptr && currentIndex().isValid();
	// without a breadboard there is no hole to read, only the table itself
	setAccessibleName((arrival.isEmpty() || hasHole) ? tr("Breadboard grid") : tr("%1. This sketch has no breadboard", "sketch and view name").arg(arrival));
	if (grid() == nullptr) return;
	grid()->setReading(QString());
	grid()->setArrival(arrival);
	if (hasHole && !arrival.isEmpty()) {
		grid()->setSpokenPrefix(currentIndex(), QString());
		grid()->setKnownHole(QModelIndex());
	}
}

void BreadboardGridView::currentChanged(const QModelIndex & current, const QModelIndex & previous)
{
	// Set the extra words first: the base class tells the screen reader to
	// read the cell.
	if (grid() != nullptr) {
		grid()->setReading(QString());
		grid()->setArrival(QString());
		grid()->setKnownHole(QModelIndex());
	}
	if (grid() != nullptr && current.isValid()) {
		QStringList prefix;
		if (!m_requestedPrefix.isEmpty()) prefix << m_requestedPrefix;
		const BreadboardLayout & layout = grid()->layout();
		if (!previous.isValid() || layout.row(previous.row()).section != layout.row(current.row()).section) {
			prefix << layout.sectionName(current.row());
		}
		if (!previous.isValid() || previous.row() != current.row()) {
			const BreadboardLayout::Sign sign = layout.row(current.row()).sign;
			if (sign == BreadboardLayout::Sign::Plus) prefix << tr("Red");
			if (sign == BreadboardLayout::Sign::Minus) prefix << tr("Black");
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
	InsideDialog dialog(tr("Go to hole"), this);
	auto * layout = new QVBoxLayout(&dialog);
	auto * label = new QLabel(tr("Hole, such as E12:"), &dialog);
	auto * edit = new QLineEdit(&dialog);
	label->setBuddy(edit);
	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	layout->addWidget(label);
	layout->addWidget(edit);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	edit->setFocus();
	if (dialog.exec() != QDialog::Accepted) return;
	const QString text = edit->text();

	int row = 0, column = 0;
	if (!grid()->layout().parseHoleName(text, row, column)) {
		Q_EMIT messageReady(tr("There is no hole called %1 on this breadboard.").arg(text.trimmed()));
		return;
	}
	// if this is the same hole, it is read because the focus comes back to it
	const QModelIndex index = grid()->index(row, column);
	if (index != currentIndex()) goTo(index);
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
	: QWidget(parent), m_sketch(sketch), m_reader(sketch), m_undoStack(undoStack)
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
		m_undoIndex = undoStack->index();
		m_undoCount = undoStack->count();
		connect(undoStack, &QUndoStack::indexChanged, this, &BreadboardGridPanel::undoIndexChanged);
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
	connect(m_view, &BreadboardGridView::placeRequested, this, &BreadboardGridPanel::choosePart);
	connect(m_view, &BreadboardGridView::moveRequested, this, [this]() { pickUp(0); });
	connect(m_view, &BreadboardGridView::rotateRequested, this, [this]() { isHolding() ? turn() : pickUp(1); });
	connect(m_view, &BreadboardGridView::deleteRequested, this, &BreadboardGridPanel::deleteHere);
	connect(m_view, &BreadboardGridView::bendLegsRequested, this, &BreadboardGridPanel::startBendingLegs);
	connect(m_view, &BreadboardGridView::besideRequested, this, &BreadboardGridPanel::putBeside);
	connect(m_view, &BreadboardGridView::wireRequested, this, &BreadboardGridPanel::wireHere);
	connect(m_view, &BreadboardGridView::colorRequested, this, &BreadboardGridPanel::chooseColor);
	connect(m_view, &BreadboardGridView::reportRequested, this, &BreadboardGridPanel::showReport);
	connect(m_view, &BreadboardGridView::pcbReportRequested, this, &BreadboardGridPanel::showPcbReport);
	connect(m_view, &BreadboardGridView::stepRequested, this, &BreadboardGridPanel::goToStep);
	connect(m_view, &BreadboardGridView::editRequested, this, &BreadboardGridPanel::editPart);
	connect(m_view, &BreadboardGridView::simulatorRequested, this, &BreadboardGridPanel::toggleSimulator);
	connect(m_view, &BreadboardGridView::timedRunRequested, this, &BreadboardGridPanel::toggleTimedRun);
	connect(m_view, &BreadboardGridView::pauseRequested, this, &BreadboardGridPanel::togglePause);
	connect(m_view, &BreadboardGridView::timeStepRequested, this, &BreadboardGridPanel::goToTimeStep);
	connect(m_view, &BreadboardGridView::switchRequested, this, &BreadboardGridPanel::goToSwitch);
	connect(m_view, &BreadboardGridView::historyRequested, this, &BreadboardGridPanel::showHistory);
	m_beepTimer.setSingleShot(true);
	connect(&m_beepTimer, &QTimer::timeout, this, &BreadboardGridPanel::beepWaiting);
	connect(m_view, &BreadboardGridView::resultsRequested, this, [this]() { showMessage(m_reader.summary(channelsNow())); });
	connect(m_view, &BreadboardGridView::readingRequested, this, &BreadboardGridPanel::showReading);
	connect(m_view, &BreadboardGridView::useRequested, this, &BreadboardGridPanel::usePart);
	connect(m_view, &BreadboardGridView::confirmRequested, this, [this]() {
		if (isHolding()) confirm();
		else if (isWiring()) wireHere();
		else showMenu();
	});
	connect(m_parts, &QTreeWidget::currentItemChanged, this, [this]() { if (isWiring()) updatePreview(); });
	connect(m_view, &BreadboardGridView::cancelRequested, this, [this]() {
		if (!isHolding() && !isWiring()) return;
		stopWiring();
		cancelHolding(tr("Cancelled. Nothing was changed."));
	});
	m_parts->installEventFilter(this);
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
}

void BreadboardGridPanel::sayIfEmpty()
{
	if (m_model->rowCount() == 0) showMessage(tr("This sketch has no breadboard"));
}

void BreadboardGridPanel::showEvent(QShowEvent * event)
{
	QWidget::showEvent(event);
	refresh();
}

void BreadboardGridPanel::hideEvent(QHideEvent * event)
{
	stopWiring();
	if (isHolding()) stopHolding();
	if (m_sketch != nullptr) m_sketch->setKeyboardCursor(nullptr);
	QWidget::hideEvent(event);
}

void BreadboardGridPanel::showSpeechSettings()
{
	SpeechSettings dialog(window());
	const bool changed = dialog.exec() == QDialog::Accepted;
	refresh();
	m_view->setFocus(Qt::OtherFocusReason);
	if (changed) showMessage(tr("Settings saved"));
}

void BreadboardGridPanel::refresh()
{
	m_model->setHoleSpeech(SpeechSettings::holeSpeech());
	updateBreadboards();
	updateParts();
}

void BreadboardGridPanel::updateBreadboards()
{
	if (m_sketch == nullptr) return;
	const QList<ItemBase *> found = CircuitText::breadboards(m_sketch);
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

	const QList<ItemBase *> parts = CircuitText::parts(m_sketch);
	struct Pin { QString text; ConnectorItem * connector; };
	QList<QPair<QString, QList<Pin>>> contents;
	QList<ItemBase *> owners = parts;
	QStringList signature;
	Q_FOREACH (ItemBase * part, parts) {
		QList<Pin> pins;
		Q_FOREACH (ConnectorItem * connector, BreadboardGridModel::pinsInOrder(part)) {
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

	auto objectOf = [](QTreeWidgetItem * item) { return item->data(0, Qt::UserRole).value<QPointer<QObject>>().data(); };
	QObject * current = (m_parts->currentItem() != nullptr) ? objectOf(m_parts->currentItem()) : nullptr;
	QSet<QObject *> open;
	for (int i = 0; i < m_parts->topLevelItemCount(); i++) {
		if (m_parts->topLevelItem(i)->isExpanded()) open.insert(objectOf(m_parts->topLevelItem(i)));
	}

	m_parts->clear();
	for (const auto & part : contents) {
		auto * item = new QTreeWidgetItem(m_parts, QStringList(part.first));
		item->setData(0, Qt::UserRole, QVariant::fromValue(QPointer<QObject>(owners.takeFirst())));
		for (const Pin & pin : part.second) {
			auto * child = new QTreeWidgetItem(item, QStringList(pin.text));
			child->setData(0, Qt::UserRole, QVariant::fromValue(QPointer<QObject>(pin.connector)));
		}
		item->setExpanded(open.contains(objectOf(item)));
	}
	if (current == nullptr) return;
	for (QTreeWidgetItemIterator it(m_parts); *it != nullptr; ++it) {
		if (objectOf(*it) == current) {
			m_parts->setCurrentItem(*it);
			break;
		}
	}
}

void BreadboardGridPanel::activatePart(QTreeWidgetItem * item)
{
	if (isWiring()) {
		// this rebuilds the list, so let it finish with the key first
		QTimer::singleShot(0, this, &BreadboardGridPanel::wireHere);
		return;
	}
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
	m_details->setPlainText(isHolding() ? describeHeld(index) : m_model->details(index));
	updatePreview();
	if (m_sketch != nullptr) m_sketch->setKeyboardCursor(isVisible() ? m_model->connectorAt(index) : nullptr);
}

void BreadboardGridPanel::showMessage(const QString & message)
{
	m_model->setReading(QString());
	m_details->setPlainText(message);
	QWidget * source = m_parts->hasFocus() ? static_cast<QWidget *>(m_parts) : m_view;
	Accessibility::announce(source, message);
}

//////////////////////////////////////////////
// placing, moving and deleting

bool BreadboardGridPanel::isHolding() const
{
	return m_heldModel != nullptr || m_heldItem != nullptr;
}

bool BreadboardGridPanel::isWiring() const
{
	return m_wireStart != nullptr;
}

bool BreadboardGridPanel::checkFree()
{
	if (isWiring()) {
		showMessage(tr("You are drawing a wire from %1. Press W at the other end, or Escape to cancel.").arg(m_model->connectorName(m_wireStart)));
		return false;
	}
	if (!isHolding()) return true;
	showMessage(tr("You are holding %1. Press Enter to put it down, or Escape to cancel.").arg(m_held.title));
	return false;
}

QString BreadboardGridPanel::heldPinName(const HeldPin & pin) const
{
	bool isNumber = false;
	pin.name.toInt(&isNumber);
	return isNumber ? tr("pin %1").arg(pin.name) : pin.name;
}

void BreadboardGridPanel::choosePart()
{
	if (!checkFree() || m_sketch == nullptr) return;

	PartChooserDialog dialog(m_sketch, this);
	const bool chosen = dialog.exec() == QDialog::Accepted && dialog.chosenPart() != nullptr;
	m_view->setFocus(Qt::OtherFocusReason);
	if (!chosen) return;

	HeldPart part;
	if (!m_sketch->measurePart(dialog.chosenPart(), part)) {
		showMessage(tr("This part cannot be used on the breadboard"));
		return;
	}
	m_heldModel = dialog.chosenPart();
	m_held = part;

	bool plugs = false;
	Q_FOREACH (const HeldPin & pin, part.pins) plugs = plugs || pin.plugs;
	if (!plugs || part.isBreadboard || m_model->rowCount() == 0) {
		// there is nothing to plug in, or nothing to plug it into
		putBeside();
		return;
	}
	startHolding(part, QString(), true);
}

void BreadboardGridPanel::pickUp(int quarterTurns)
{
	if (!checkFree() || m_sketch == nullptr) return;

	const QModelIndex index = m_view->currentIndex();
	const QList<ItemBase *> parts = m_model->partsAt(index);
	if (parts.isEmpty()) {
		showMessage(tr("There is no part in this hole"));
		return;
	}
	ItemBase * part = parts.first();
	if (part->moveLock()) {
		showMessage(tr("%1 is locked").arg(BreadboardGridModel::partName(part)));
		return;
	}

	QString pinID;
	for (const QPointer<ConnectorItem> & other : m_model->connectorAt(index)->connectedToItems()) {
		if (other != nullptr && other->attachedTo() != nullptr && other->attachedTo()->layerKinChief() == part) pinID = other->connectorSharedID();
	}
	HeldPart held = m_sketch->measurePart(part);
	held.title = BreadboardGridModel::partName(part);
	m_heldItem = part;
	m_quarterTurns = quarterTurns;
	startHolding(held, pinID);
}

void BreadboardGridPanel::startHolding(const HeldPart & part, const QString & anchorID, bool arriving)
{
	m_held = part;
	m_anchor = -1;
	for (int i = 0; i < part.pins.count(); i++) {
		const HeldPin & pin = part.pins.at(i);
		if (!pin.plugs) continue;
		if (pin.id == anchorID) {
			m_anchor = i;
			break;
		}
		// a new part goes to the right of the chosen hole, and a chip goes
		// above it, across the centre gap
		if (m_anchor >= 0) {
			const QPointF best = part.pins.at(m_anchor).pos;
			const bool level = qAbs(pin.pos.x() - best.x()) < SamePosition;
			if (level ? pin.pos.y() <= best.y() : pin.pos.x() > best.x()) continue;
		}
		m_anchor = i;
	}
	m_bendingLeg = -1;
	m_legHoles.clear();
	m_warned.clear();
	m_model->setDescriber([this](const QModelIndex & index) { return describeHeld(index); });
	updatePreview();
	QString message = tr("Holding %1. %2").arg(m_held.title, describeHeld(m_view->currentIndex()));
	const QList<Landing> pins = landings(m_view->currentIndex());
	const bool misses = std::any_of(pins.begin(), pins.end(), [](const Landing & landing) { return landing.hole == nullptr; });
	if (!m_keysExplained) {
		m_keysExplained = true;
		message += tr(". Arrow keys move it, R turns it, Enter puts it down and Escape cancels. B chooses a hole for each leg that bends, and O puts a new part beside the breadboard.");
	}
	else if (misses && m_heldModel != nullptr) {
		message += tr(". Press O to put it beside the breadboard instead.");
	}
	if (arriving && QAccessible::isActive()) {
		m_details->setPlainText(message);
		m_model->setReading(message);
		return;
	}
	showMessage(message);
}

void BreadboardGridPanel::stopHolding()
{
	m_heldModel = nullptr;
	m_heldItem = nullptr;
	m_quarterTurns = 0;
	m_bendingLeg = -1;
	m_legHoles.clear();
	m_warned.clear();
	m_model->setDescriber(nullptr);
	if (m_sketch != nullptr) m_sketch->setKeyboardPreview(QPolygonF(), QList<QPointF>());
}

void BreadboardGridPanel::cancelHolding(const QString & message)
{
	stopHolding();
	showMessage(tr("%1 %2").arg(message, m_model->shortDescription(m_view->currentIndex())));
}

void BreadboardGridPanel::turn()
{
	if (m_bendingLeg >= 0) {
		showMessage(tr("Choose a hole for each leg, or press Escape to cancel"));
		return;
	}
	m_quarterTurns = (m_quarterTurns + 1) % 4;
	m_warned.clear();
	updatePreview();
	showMessage(tr("Turned to %1 degrees. %2").arg(m_quarterTurns * 90).arg(describeHeld(m_view->currentIndex())));
}

QList<BreadboardGridPanel::Landing> BreadboardGridPanel::landings(const QModelIndex & index) const
{
	QList<Landing> result;
	ConnectorItem * target = m_model->connectorAt(index);
	if (m_anchor < 0) return result;

	const QTransform rotation = QTransform().rotate(m_quarterTurns * 90);
	const QPointF anchor = m_held.pins.at(m_anchor).pos;
	auto land = [&](const HeldPin & pin) {
		Landing landing;
		landing.pin = pin;
		if (target != nullptr) landing.hole = m_model->holeAt(target->sceneAdjustedTerminalPoint(nullptr) + rotation.map(pin.pos - anchor));
		return landing;
	};
	result.append(land(m_held.pins.at(m_anchor)));
	for (int i = 0; i < m_held.pins.count(); i++) {
		if (i != m_anchor && m_held.pins.at(i).plugs) result.append(land(m_held.pins.at(i)));
	}
	return result;
}

QStringList BreadboardGridPanel::problems(const QList<Landing> & landings) const
{
	QStringList result, missing;
	for (const Landing & landing : landings) {
		if (landing.hole == nullptr) {
			missing.append(heldPinName(landing.pin));
			continue;
		}
		const QStringList others = m_model->occupants(landing.hole, m_heldItem);
		if (!others.isEmpty()) result << tr("%1 already has %2").arg(m_model->connectorName(landing.hole), others.join(", "));
	}
	if (missing.count() > MaxPinsSpoken) result.prepend(tr("%1 pins miss the holes").arg(missing.count()));
	else if (!missing.isEmpty()) result.prepend(tr("no hole for %1").arg(missing.join(", ")));

	for (int i = 0; i < landings.count(); i++) {
		for (int j = i + 1; j < landings.count(); j++) {
			const Landing & a = landings.at(i);
			const Landing & b = landings.at(j);
			if (a.hole == nullptr || b.hole == nullptr) continue;
			if (!a.pin.bus.isEmpty() && a.pin.bus == b.pin.bus) continue;		// joined inside the part anyway
			const bool same = a.hole == b.hole || (!a.hole->busID().isEmpty() && a.hole->busID() == b.hole->busID());
			if (!same) continue;
			result << tr("%1 and %2 would be joined by the same strip").arg(heldPinName(a.pin), heldPinName(b.pin));
			if (landings.count() > MaxPinsSpoken) return result;		// one is enough to say about a chip
		}
	}
	return result;
}

QString BreadboardGridPanel::describeHeld(const QModelIndex & index) const
{
	if (!index.isValid()) return QString();
	const QString here = m_model->layout().holeName(index.row(), index.column());
	ConnectorItem * hole = m_model->connectorAt(index);

	if (m_bendingLeg >= 0) {
		const QString leg = heldPinName(m_held.pins.at(m_bendingLeg));
		if (hole == nullptr) return tr("%1, no hole").arg(here);
		const QStringList others = m_model->occupants(hole, m_heldItem);
		return others.isEmpty() ? tr("%1 for %2").arg(here, leg) : tr("%1 for %2. Already has %3").arg(here, leg, others.join(", "));
	}
	if (hole == nullptr) return tr("%1, no hole").arg(here);

	const QList<Landing> pins = landings(index);
	QString result;
	if (pins.count() <= MaxPinsSpoken) {
		QStringList places;
		for (const Landing & landing : pins) {
			if (landing.hole != nullptr) places << tr("%1 at %2").arg(heldPinName(landing.pin), m_model->connectorName(landing.hole));
		}
		result = places.join(", ");
	}
	else {
		int first = index.column(), last = index.column(), top = index.row(), bottom = index.row();
		for (const Landing & landing : pins) {
			const QModelIndex at = m_model->indexOf(landing.hole);
			if (!at.isValid()) continue;
			first = qMin(first, at.column());
			last = qMax(last, at.column());
			top = qMin(top, at.row());
			bottom = qMax(bottom, at.row());
		}
		result = tr("%1 at %2. %3 pins, columns %4 to %5, rows %6 to %7").arg(heldPinName(pins.first().pin), here).arg(pins.count())
				 .arg(first + 1).arg(last + 1).arg(m_model->layout().rowName(top), m_model->layout().rowName(bottom));
	}
	const QStringList warnings = problems(pins);
	return warnings.isEmpty() ? result : tr("%1. Warning: %2").arg(result, warnings.join(". "));
}

QString BreadboardGridPanel::describePlaced(ItemBase * part) const
{
	QStringList places, loose;
	int count = 0;
	Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
		if (pin->connectorType() != Connector::Male) continue;
		QString place;
		for (const QPointer<ConnectorItem> & other : pin->connectedToItems()) {
			if (m_model->indexOf(other).isValid()) place = m_model->connectorName(other);
		}
		count++;
		if (place.isEmpty()) loose << BreadboardGridModel::pinName(pin);
		else places << tr("%1 in %2").arg(BreadboardGridModel::pinName(pin), place);
	}
	if (places.isEmpty()) return tr("beside the breadboard");
	QString result = places.mid(0, MaxPinsSpoken).join(", ");
	if (places.count() > MaxPinsSpoken) result = tr("%1 of %2 pins in holes. %3, and so on").arg(places.count()).arg(count).arg(places.mid(0, 2).join(", "));
	if (!loose.isEmpty()) result += tr(". Not in a hole: %1").arg(loose.mid(0, MaxPinsSpoken).join(", "));
	return result;
}

void BreadboardGridPanel::updatePreview()
{
	if (m_sketch == nullptr) return;
	if (isWiring()) {
		const QPointF start = m_wireStart->sceneAdjustedTerminalPoint(nullptr);
		ConnectorItem * end = currentConnector();
		QList<QPointF> ends { start };
		if (end != nullptr) ends << end->sceneAdjustedTerminalPoint(nullptr);
		m_sketch->setKeyboardPreview(QPolygonF(ends), ends);
		return;
	}
	ConnectorItem * target = m_model->connectorAt(m_view->currentIndex());
	if (!isHolding() || target == nullptr || m_anchor < 0) {
		m_sketch->setKeyboardPreview(QPolygonF(), QList<QPointF>());
		return;
	}
	const QPointF hole = target->sceneAdjustedTerminalPoint(nullptr);
	QList<QPointF> pins;
	if (m_bendingLeg >= 0) {
		Q_FOREACH (ConnectorItem * chosen, m_legHoles) pins << chosen->sceneAdjustedTerminalPoint(nullptr);
		m_sketch->setKeyboardPreview(QPolygonF(), pins << hole);
		return;
	}
	const QPointF anchor = m_held.pins.at(m_anchor).pos;
	const QTransform place = QTransform::fromTranslate(-anchor.x(), -anchor.y()) * QTransform().rotate(m_quarterTurns * 90)
							 * QTransform::fromTranslate(hole.x(), hole.y());
	Q_FOREACH (const HeldPin & pin, m_held.pins) {
		if (pin.plugs) pins << place.map(pin.pos);
	}
	m_sketch->setKeyboardPreview(place.map(m_held.body), pins);
}

void BreadboardGridPanel::startBendingLegs()
{
	if (!isHolding()) {
		showMessage(tr("Pick up a part first, with P or M"));
		return;
	}
	if (m_bendingLeg >= 0) return;
	int first = -1;
	for (int i = m_held.pins.count() - 1; i >= 0; i--) {
		if (!m_held.pins.at(i).plugs) continue;
		if (!m_held.pins.at(i).bends) {
			showMessage(tr("The legs of %1 do not bend").arg(m_held.title));
			return;
		}
		first = i;
	}
	if (first < 0) return;
	m_bendingLeg = first;
	m_legHoles.clear();
	m_warned.clear();
	updatePreview();
	showMessage(tr("Choose a hole for %1, then press Enter").arg(heldPinName(m_held.pins.at(first))));
}

void BreadboardGridPanel::putBeside()
{
	if (!isHolding()) {
		showMessage(tr("Pick up a part first, with P or M"));
		return;
	}
	if (m_heldItem != nullptr) {
		showMessage(tr("Only a new part can be put beside the breadboard"));
		return;
	}
	m_legHoles.clear();
	putDown(QString(), QModelIndex());
}

void BreadboardGridPanel::confirm()
{
	const QModelIndex index = m_view->currentIndex();
	ConnectorItem * hole = m_model->connectorAt(index);
	if (hole == nullptr) {
		showMessage(tr("There is no hole here"));
		return;
	}

	QList<Landing> pins;
	if (m_bendingLeg >= 0) {
		m_legHoles.insert(m_held.pins.at(m_bendingLeg).id, hole);
		for (int i = m_bendingLeg + 1; i < m_held.pins.count(); i++) {
			if (!m_held.pins.at(i).plugs) continue;
			const QString placed = heldPinName(m_held.pins.at(m_bendingLeg));
			m_bendingLeg = i;
			updatePreview();
			showMessage(tr("%1 at %2. Now choose a hole for %3").arg(placed, m_model->connectorName(hole), heldPinName(m_held.pins.at(i))));
			return;
		}
		Q_FOREACH (const HeldPin & pin, m_held.pins) {
			if (pin.plugs) pins.append({pin, m_legHoles.value(pin.id)});
		}
	}
	else {
		pins = landings(index);
	}

	const QString warning = problems(pins).join(". ");
	// remember the place as well, so that moving on asks again
	const QString key = QString("%1 %2 %3 %4").arg(index.row()).arg(index.column()).arg(m_quarterTurns).arg(warning);
	if (!warning.isEmpty() && m_warned != key) {
		m_warned = key;
		showMessage(tr("Warning: %1. Press Enter again to put it here anyway, or Escape to cancel.").arg(warning));
		return;
	}
	putDown(m_held.pins.at(m_anchor).id, index);
}

void BreadboardGridPanel::putDown(const QString & pinID, const QModelIndex & index)
{
	const QPointer<ModelPart> model = m_heldModel;
	QPointer<ItemBase> part = m_heldItem;
	const QHash<QString, ConnectorItem *> legs = m_legHoles;
	const double degrees = m_quarterTurns * 90;
	ConnectorItem * hole = m_model->connectorAt(index);
	const QPointF target = (hole != nullptr) ? hole->sceneAdjustedTerminalPoint(nullptr) : QPointF();
	const bool isNew = model != nullptr;
	stopHolding();

	m_changing = true;
	bool done = true;
	if (isNew) {
		part = m_sketch->placePart(model, degrees, pinID, target, legs);
		done = part != nullptr;
	}
	else {
		done = m_sketch->movePart(part, degrees, pinID, target, legs);
	}
	m_changing = false;
	refresh();

	if (!done || part == nullptr) {
		showMessage(isNew ? tr("The part could not be placed") : tr("The part could not be moved"));
		return;
	}
	QString place = describePlaced(part);
	if (isNew && index.isValid() == false) place = tr("beside the breadboard. Press L for its pins");
	showMessage((isNew ? tr("Placed %1, %2: %3") : tr("Moved %1, %2: %3")).arg(BreadboardGridModel::partName(part), part->title(), place));
}

ConnectorItem * BreadboardGridPanel::currentConnector() const
{
	if (!m_parts->hasFocus()) return m_model->connectorAt(m_view->currentIndex());
	QTreeWidgetItem * item = m_parts->currentItem();
	if (item == nullptr) return nullptr;
	return qobject_cast<ConnectorItem *>(item->data(0, Qt::UserRole).value<QPointer<QObject>>().data());
}

void BreadboardGridPanel::wireHere()
{
	if (m_sketch == nullptr || (!isWiring() && !checkFree())) return;
	if (isHolding()) return;

	ConnectorItem * end = currentConnector();
	if (end == nullptr) {
		showMessage(m_parts->hasFocus() ? tr("Choose a pin for the wire. Right Arrow opens the pins of a part.") : tr("There is no hole here"));
		return;
	}
	// A real wire cannot share a hole with a leg, so a pin that is plugged in
	// is reached through an empty hole of the same strip.
	QString place;
	for (const QPointer<ConnectorItem> & other : end->connectedToItems()) {
		if (!m_model->indexOf(other).isValid()) continue;
		ConnectorItem * hole = m_model->freeHoleNear(other);
		if (hole == nullptr) hole = other;
		place = tr("%1, joined to %2").arg(m_model->connectorName(hole), m_model->connectorName(end));
		end = hole;
		break;
	}
	if (place.isEmpty()) place = m_model->connectorName(end);

	QStringList warnings;
	const QStringList others = m_model->indexOf(end).isValid() ? m_model->occupants(end, nullptr) : QStringList();
	if (!others.isEmpty()) {
		QString used = tr("%1 already has %2").arg(m_model->connectorName(end), others.join(", "));
		ConnectorItem * free = m_model->freeHoleNear(end);
		if (free != nullptr) used += tr(". %1 is empty and joined to it").arg(m_model->connectorName(free));
		warnings << used;
	}

	if (!isWiring()) {
		m_wireStart = end;
		m_warned.clear();
		updatePreview();
		QString message = tr("Wire started at %1").arg(place);
		if (!warnings.isEmpty()) message += tr(". Warning: %1").arg(warnings.first());
		if (!m_wireKeysExplained) {
			m_wireKeysExplained = true;
			message += tr(". Go to the other end and press W again, or Escape to cancel. Press K to choose a color, or L to choose a pin in the parts list.");
		}
		showMessage(message);
		return;
	}

	if (end == m_wireStart) {
		showMessage(tr("The wire starts at %1. Go to the other end and press W, or Escape to cancel.").arg(place));
		return;
	}
	if (BreadboardGridModel::joinedTo(m_wireStart).contains(end)) {
		warnings.prepend(tr("%1 and %2 are already joined, so this wire would do nothing").arg(m_model->connectorName(m_wireStart), m_model->connectorName(end)));
	}
	const QString warning = warnings.join(". ");
	const QString key = QString("wire %1 %2 %3").arg(end->attachedToID()).arg(end->connectorSharedID(), warning);
	if (!warning.isEmpty() && m_warned != key) {
		m_warned = key;
		showMessage(tr("Warning: %1. Press W again to add it anyway, or Escape to cancel.").arg(warning));
		return;
	}

	const QString from = m_model->connectorName(m_wireStart);
	ConnectorItem * start = m_wireStart;
	stopWiring();
	m_changing = true;
	Wire * wire = m_sketch->connectWire(start, end, tr("Add wire from %1 to %2").arg(from, m_model->connectorName(end)));
	m_changing = false;
	refresh();
	if (wire == nullptr) {
		showMessage(tr("The wire could not be added"));
		return;
	}
	showMessage(tr("Wire added, %1 to %2, %3").arg(from, place, Wire::colorTrans.key(wire->colorString(), wire->colorString())));
}

void BreadboardGridPanel::stopWiring()
{
	if (!isWiring()) return;
	m_wireStart = nullptr;
	m_warned.clear();
	updatePreview();
}

void BreadboardGridPanel::chooseColor()
{
	if (m_sketch == nullptr || (!isWiring() && !checkFree())) return;

	QWidget * source = m_parts->hasFocus() ? static_cast<QWidget *>(m_parts) : m_view;
	const QPoint corner = m_parts->hasFocus() ? m_parts->viewport()->mapToGlobal(m_parts->visualItemRect(m_parts->currentItem()).bottomLeft())
											  : m_view->viewport()->mapToGlobal(m_view->visualRect(m_view->currentIndex()).bottomLeft());
	QPointer<Wire> wire;
	if (!isWiring()) {
		const QList<ItemBase *> wires = BreadboardGridModel::wiresAt(currentConnector());
		if (wires.isEmpty()) {
			showMessage(tr("There is no wire here. Press W to start one."));
			return;
		}
		wire = qobject_cast<Wire *>(wires.first());
		if (wires.count() > 1) {
			QMenu which(this);
			Q_FOREACH (ItemBase * item, wires) which.addAction(tr("Color of %1").arg(m_model->wireName(item)))->setData(QVariant::fromValue(QPointer<QObject>(item)));
			which.setActiveAction(which.actions().first());
			QAction * chosen = which.exec(corner);
			wire = (chosen != nullptr) ? qobject_cast<Wire *>(chosen->data().value<QPointer<QObject>>().data()) : nullptr;
		}
		if (wire == nullptr) {
			source->setFocus(Qt::OtherFocusReason);
			return;
		}
	}

	const QString now = (wire != nullptr) ? wire->colorString() : m_sketch->nextWireColor();
	QMenu menu(this);
	Q_FOREACH (const QString & name, Wire::colorNames) {
		QAction * action = menu.addAction(name);
		action->setCheckable(true);
		action->setChecked(Wire::colorTrans.value(name) == now);
		if (action->isChecked()) menu.setActiveAction(action);
	}
	if (menu.activeAction() == nullptr) menu.setActiveAction(menu.actions().first());
	QAction * chosen = menu.exec(corner);
	source->setFocus(Qt::OtherFocusReason);
	if (chosen == nullptr) return;

	const QString name = chosen->text();
	const bool changing = wire != nullptr;
	m_sketch->colorWire(wire, Wire::colorTrans.value(name));
	const QString message = changing ? tr("%1 is now %2. New wires will be %2 too.").arg(m_model->wireName(wire), name)
									 : tr("The wire will be %1").arg(name);
	QTimer::singleShot(0, this, [this, message]() { showMessage(message); });
}

QString BreadboardGridPanel::sketchTitle() const
{
	const QString name = m_sketchName ? QFileInfo(m_sketchName()).completeBaseName() : QString();
	return name.isEmpty() ? tr("Untitled sketch") : name;
}

void BreadboardGridPanel::showText(CircuitTextDialog & dialog)
{
	const QPointer<QWidget> focus = QApplication::focusWidget();
	dialog.exec();
	if (focus != nullptr) focus->setFocus(Qt::OtherFocusReason);
	if (!dialog.savedFile().isEmpty()) showMessage(tr("Saved %1").arg(QDir::toNativeSeparators(dialog.savedFile())));
}

void BreadboardGridPanel::showReport()
{
	if (m_sketch == nullptr || !checkFree()) return;
	const QString text = CircuitText(m_sketch).report(sketchTitle());
	CircuitTextDialog dialog(tr("Circuit Report"), tr("%1 report.txt").arg(sketchTitle()), [text](const QString &) { return text; }, false, window());
	showText(dialog);
}

void BreadboardGridPanel::showPcbReport()
{
	if (m_sketch == nullptr || !checkFree()) return;
	const QString text = PcbText(m_pcb, m_sketch).report(sketchTitle());
	CircuitTextDialog dialog(tr("PCB Report"), tr("%1 PCB report.txt").arg(sketchTitle()), [text](const QString &) { return text; }, false, window());
	showText(dialog);
}

void BreadboardGridPanel::showInstructions()
{
	if (m_sketch == nullptr || !checkFree()) return;
	const CircuitText circuit(m_sketch);
	const QString title = sketchTitle();
	CircuitTextDialog dialog(tr("Build Instructions"), tr("%1 build instructions.txt").arg(title),
							 [&circuit, title](const QString & description) { return circuit.instructions(title, description); }, true, window());
	showText(dialog);
}

void BreadboardGridPanel::goToStep(int direction)
{
	if (m_sketch == nullptr || !checkFree()) return;
	const QList<CircuitText::Step> steps = CircuitText(m_sketch).steps();
	if (steps.isEmpty()) {
		showMessage(tr("There is nothing to build yet"));
		return;
	}
	m_step = qMin(m_step, int(steps.count()));		// the sketch may have changed
	m_step += direction;
	if (m_step >= steps.count()) {
		m_step = -1;
		showMessage(tr("That was the last step. Press S to start again."));
		return;
	}
	if (m_step < 0) {
		m_step = -1;
		showMessage(tr("Press S for the first step"));
		return;
	}
	const CircuitText::Step & step = steps.at(m_step);
	if (step.hole != nullptr) {
		const int board = m_boards.indexOf(step.hole->attachedTo()->layerKinChief());
		if (board >= 0 && m_boards.at(board) != m_model->breadboard()) m_boardBox->setCurrentIndex(board);
		const QModelIndex index = m_model->indexOf(step.hole);
		if (index.isValid()) m_view->goTo(index);
	}
	showMessage(tr("Step %1 of %2. %3").arg(m_step + 1).arg(steps.count()).arg(step.text));
}

ItemBase * BreadboardGridPanel::currentPart() const
{
	if (!m_parts->hasFocus()) {
		const QList<ItemBase *> parts = m_model->partsAt(m_view->currentIndex());
		return parts.isEmpty() ? nullptr : parts.first();
	}
	QTreeWidgetItem * item = m_parts->currentItem();
	if (item != nullptr && item->parent() != nullptr) item = item->parent();
	return item == nullptr ? nullptr : qobject_cast<ItemBase *>(item->data(0, Qt::UserRole).value<QPointer<QObject>>().data());
}

void BreadboardGridPanel::selectOnly(ItemBase * part)
{
	m_sketch->scene()->clearSelection();
	m_sketch->selectItemForCommand(part->id(), true, true, true);
}

void BreadboardGridPanel::editPart()
{
	if (m_sketch == nullptr || !checkFree()) return;
	ItemBase * part = currentPart();
	if (part == nullptr) {
		showMessage(tr("There is no part in this hole"));
		return;
	}
	selectOnly(part);
	QStringList fields;
	Q_FOREACH (const QString & key, part->modelPart()->displayKeys()) fields << ItemBase::translatePropertyName(key);
	Q_EMIT editPartRequested(tr("%1, %2", "part label, part title").arg(BreadboardGridModel::partName(part), part->title()), fields);
}

void BreadboardGridPanel::setSimulator(Simulator * simulator)
{
	m_simulator = simulator;
	m_reader.setSimulator(simulator);
	if (simulator == nullptr) return;
	connect(simulator, &Simulator::simulationStartedOrStopped, this, [this](bool running) {
		m_reader.forget();
		takeUnsaid();
		m_warnedParts.clear();
		m_justStarted = running;
		m_justUsed = m_justRestarted = m_justStepped = false;
		if (!running && isVisible()) showMessage(tr("Simulator stopped"));
	});
	connect(simulator, &Simulator::timedRunStarted, this, [this]() { m_justRestarted = !m_justStarted; });
	connect(simulator, &Simulator::timedRunFinished, this, &BreadboardGridPanel::timedRunFinished);
	connect(simulator, &Simulator::resultsShown, this, &BreadboardGridPanel::showResults);
}

void BreadboardGridPanel::toggleSimulator()
{
	if (m_simulator == nullptr || !checkFree()) return;
	if (m_simulator->isSimulating()) m_simulator->stopSimulation();
	else if (!m_simulator->isEnabled()) showMessage(tr("The simulator is turned off in Fritzing's settings"));
	else m_simulator->startSimulation();
}

void BreadboardGridPanel::showResults()
{
	// a run over time plays on for a moment until it starts again with the change
	if (m_justUsed && m_simulator->isTimed() && !m_justStarted && !m_justRestarted && !m_justStepped) return;
	QList<SimulatorReader::Change> changes = m_reader.changes(m_active);
	if (m_isJumping) return;
	const bool started = m_justStarted, used = m_justUsed, restarted = m_justRestarted, stepped = m_justStepped;
	m_justStarted = m_justUsed = m_justRestarted = m_justStepped = false;
	if (!isVisible()) return;		// only for people who use the grid
	const bool timed = m_simulator->isTimed();
	if (stepped && timed) beepMoment(m_active.wentOn);
	// over time only going on beeps, or LEDs that take turns would be hard to tell apart
	else if (timed) beepParts(m_active.wentOn, true);
	else beepParts(m_active.wentOn + m_active.brightnessChanged, true, m_active.wentOff);

	const int changeCount = int(changes.count());
	if (!SpeechSettings::usesWords()) {
		// leave out what a tone has said; a step has no tone for off
		using Change = SimulatorReader::Change;
		changes.removeIf([this, stepped, timed](const Change & change) {
			return change.kind == Change::On || (change.kind == Change::Off && !(stepped && timed))
				|| (change.kind == Change::Other && m_active.brightnessChanged.contains(change.id));
		});
	}
	const QString text = SimulatorReader::inWords(changes);
	if (timed) {
		const QString time = TimedReadings::seconds(m_simulator->timeNow());
		if (started || restarted) {
			const QString length = TimedReadings::seconds(m_simulator->startTime() + m_simulator->lastStep() * m_simulator->stepTime());
			takeUnsaid();
			m_warnedParts.clear();
			const QString message = restarted ? (text + " " + tr("The run starts again from the beginning.")).trimmed()
											  : tr("Running over time, to %1. Space pauses.").arg(length);
			startSpeaking(message);
			showMessage(message);
		}
		else if (stepped) {
			const QString now = channelsNow().isEmpty() ? QString() : channelsNow().join(". ") + ".";
			const QString all = (text + " " + now).trimmed();
			if (all.isEmpty() && changeCount > 0) showMessage(time);		// a tone said the rest
			else showMessage(tr("%1. %2", "a time, and what happens then").arg(time, all.isEmpty() ? tr("No change.") : all));
		}
		else sayWhilePlaying(changes);
		return;
	}
	if (started) showMessage(tr("Simulator running. %1").arg(m_reader.summary()));
	else if (!changes.isEmpty()) showMessage(text + (used && changeCount == 1 ? " " + tr("Nothing else changed.") : QString()));
	else if (used && changeCount == 0) showMessage(tr("Nothing changed"));
}

void BreadboardGridPanel::startSpeaking(const QString & text)
{
	m_sinceSpoken.start();
	m_speakingTime = std::max(ShortestMessage, WordTime * int(text.split(' ', Qt::SkipEmptyParts).count()));
}

QString BreadboardGridPanel::takeUnsaid()
{
	QString result = SimulatorReader::inWords(m_unsaid);
	if (!result.isEmpty() && m_leftOut > 0) result += " " + tr("%1 left out.", "changes that were too fast to say").arg(m_leftOut);
	m_unsaid.clear();
	m_leftOut = 0;
	return result;
}

void BreadboardGridPanel::sayWhilePlaying(const QList<SimulatorReader::Change> & changes)
{
	using Change = SimulatorReader::Change;
	for (const Change & change : changes) {
		// A part can be overloaded for a moment in every cycle. Once is enough
		// to know, and more would leave no time for the rest.
		if (change.kind == Change::Recovered) continue;
		if (change.kind == Change::Warning) {
			if (m_warnedParts.contains(change.id)) continue;
			m_warnedParts << change.id;
		}
		else m_leftOut += int(m_unsaid.removeIf([&change](const Change & other) { return other.id == change.id && other.kind != Change::Warning; }));
		m_unsaid << change;
	}
	if (m_unsaid.isEmpty() || (m_sinceSpoken.isValid() && m_sinceSpoken.elapsed() < m_speakingTime)) return;
	const QString text = takeUnsaid();
	startSpeaking(text);
	showMessage(text);
}

void BreadboardGridPanel::toggleTimedRun()
{
	if (m_simulator == nullptr || !checkFree()) return;
	if (m_simulator->isSimulating() && m_simulator->isTimed()) {
		m_simulator->stopSimulation();
		return;
	}
	if (!m_simulator->isEnabled()) {
		showMessage(tr("The simulator is turned off in Fritzing's settings"));
		return;
	}
	if (m_simulator->isSimulating()) m_simulator->stopSimulation();
	m_simulator->startTimedSimulation();
}

bool BreadboardGridPanel::checkTimed()
{
	if (m_simulator != nullptr && m_simulator->isSimulating() && m_simulator->isTimed()) return true;
	showMessage(tr("Press Shift+X first, to run the circuit over time"));
	return false;
}

bool BreadboardGridPanel::checkRunReady()
{
	if (!checkTimed()) return false;
	if (m_simulator->isWholeRunReady()) return true;
	showMessage(tr("The simulator is still working. Try again in a moment."));
	return false;
}

void BreadboardGridPanel::togglePause()
{
	if (!checkTimed()) return;
	if (m_simulator->isPlaying()) {
		m_simulator->setPaused(true);
		takeUnsaid();		// this says how everything is now
		showMessage(tr("Paused at %1. %2").arg(TimedReadings::seconds(m_simulator->timeNow()), m_reader.summary(channelsNow())));
		return;
	}
	const bool atEnd = m_simulator->currentStep() >= m_simulator->lastStep();
	if (atEnd) m_simulator->showStep(0);
	const QString message = atEnd ? tr("Playing again from the start") : tr("Playing from %1").arg(TimedReadings::seconds(m_simulator->timeNow()));
	takeUnsaid();
	startSpeaking(message);
	showMessage(message);
	m_simulator->setPaused(false);
}

void BreadboardGridPanel::showTimeStep(unsigned long step)
{
	m_justStepped = true;
	takeUnsaid();
	m_simulator->showStep(step);
	m_justStepped = false;
}

QStringList BreadboardGridPanel::channelsNow() const
{
	if (m_simulator == nullptr || !m_simulator->isTimed()) return QStringList();
	return TimedReadings(m_simulator, m_sketch).channelsAt(int(m_simulator->currentStep()));
}

static double loudnessOf(double amps)
{
	// Hearing needs a big difference, so this goes from a tenth of full
	// loudness for an LED that hardly shines to all of it at 20 milliamps.
	static constexpr double Faint = 0.001, Full = 0.02;
	const double part = std::log(std::max(amps, Faint) / Faint) / std::log(Full / Faint);
	return 0.2 * std::pow(10, std::min(part, 1.0));
}

void BreadboardGridPanel::beepParts(const QList<long> & on, bool goingOn, const QList<long> & off)
{
	if ((on.isEmpty() && off.isEmpty()) || !SpeechSettings::usesTones()) return;
	if (m_beepTimer.isActive()) {
		// let the part before this one finish; going off is not worth the wait
		for (long id : on) if (!m_waitingBeeps.contains(id)) m_waitingBeeps << id;
		return;
	}
	const QList<SimulatorReader::Tone> all = m_reader.tones();
	std::vector<Accessibility::Beeps> beeps;
	for (const auto & tone : all) {
		if (!on.contains(tone.id)) continue;
		// only the current of an LED is a measure of how much it does
		const double loudness = tone.beeps == 1 ? loudnessOf(m_reader.lightCurrent(tone.id, goingOn)) : 1;
		beeps.push_back({ Accessibility::distinctPitch(tone.index, tone.count), tone.beeps, tone.beeps == 1 ? 0.15 : 0.08, loudness });
	}
	for (const auto & tone : all) {
		if (off.contains(tone.id)) beeps.push_back({ Accessibility::distinctPitch(tone.index, tone.count), tone.beeps, 0.05, 0.2 });
	}
	const double seconds = Accessibility::playBeeps(beeps, 0.08);
	if (seconds > 0) m_beepTimer.start(int(seconds * 1000) + 50);
}

void BreadboardGridPanel::beepWaiting()
{
	const QList<long> waiting = m_waitingBeeps;
	m_waitingBeeps.clear();
	beepParts(waiting, true);
}

void BreadboardGridPanel::beepMoment(const QList<long> & goingOn)
{
	// what the last key started is no longer of interest
	m_beepTimer.stop();
	m_waitingBeeps.clear();
	Accessibility::stopSound();
	if (!goingOn.isEmpty()) beepParts(goingOn, true);
	else if (m_reader.hasLights()) beepParts(m_active.on, false);
	else beepChannels();
}

void BreadboardGridPanel::beepChannels() const
{
	if (!SpeechSettings::usesTones()) return;
	// in the order they are spoken, and as many beeps as the channel's number
	const TimedReadings readings(m_simulator, m_sketch);
	const size_t step = m_simulator->currentStep();
	std::vector<Accessibility::Beeps> beeps;
	for (const TimedReadings::Signal & signal : readings.signalList()) {
		if (signal.channel == 0 || step >= signal.values.size()) continue;
		beeps.push_back({ Accessibility::levelPitch(TimedReadings::levels(signal)[step]), signal.channel });
	}
	Accessibility::playBeeps(beeps, 0.25);
}

void BreadboardGridPanel::goToTimeStep(int direction)
{
	if (!checkTimed()) return;
	const unsigned long now = m_simulator->currentStep();
	m_simulator->setPaused(true);
	if (direction < 0 && now == 0) showMessage(tr("This is the start"));
	else if (direction > 0 && now >= m_simulator->lastStep()) showMessage(tr("This is the end"));
	else showTimeStep(direction > 0 ? now + 1 : now - 1);
}

void BreadboardGridPanel::goToSwitch(int direction)
{
	if (!checkRunReady()) return;
	const int now = int(m_simulator->currentStep());
	m_simulator->setPaused(true);
	const TimedReadings readings(m_simulator, m_sketch);
	const QList<int> steps = readings.switchSteps();
	const auto next = std::upper_bound(steps.begin(), steps.end(), now);
	const auto before = std::lower_bound(steps.begin(), steps.end(), now);
	if (steps.isEmpty()) showMessage(tr("Nothing goes on or off, or high or low, in this run"));
	else if (direction > 0 && next == steps.end()) showMessage(tr("Nothing goes on or off after this"));
	else if (direction < 0 && before == steps.begin()) showMessage(tr("Nothing goes on or off before this"));
	else {
		const int step = direction > 0 ? *next : *(before - 1);
		takeUnsaid();
		m_isJumping = true;
		m_simulator->showStep(step);
		m_isJumping = false;
		beepMoment(readings.partsOnAt(step));
		const QString time = TimedReadings::seconds(m_simulator->timeNow());
		const QStringList switches = SpeechSettings::usesWords() ? readings.switchesAt(step) : readings.switchesWithoutToneAt(step);
		if (switches.isEmpty()) showMessage(time);		// a tone said the rest
		else showMessage(tr("%1. %2", "a time, and what happens then").arg(time, switches.join(". ") + "."));
	}
}

void BreadboardGridPanel::timedRunFinished()
{
	if (!isVisible()) return;
	// a moment later, as the last piece of work may not be marked as done yet
	QTimer::singleShot(100, this, [this]() {
		if (m_simulator == nullptr || !m_simulator->isTimed() || m_simulator->isPlaying()) return;
		const TimedReadings readings(m_simulator, m_sketch);
		const QStringList all = readings.describeAll();
		const QString time = TimedReadings::seconds(m_simulator->timeNow());
		const QString last = takeUnsaid();
		if (!SpeechSettings::speaksSummary()) showMessage((last + " " + tr("Finished at %1").arg(time)).trimmed());
		else if (all.isEmpty()) showMessage(tr("Finished at %1. There is no LED, motor, voltmeter, buzzer or oscilloscope channel to follow. Press Q to hear what the circuit is doing.").arg(time));
		else showMessage(tr("Finished at %1. %2. Press H for the readings.").arg(time, all.join(". ")));
		if (!all.isEmpty() && SpeechSettings::playsFinishedRun()) TimedReadingsDialog::play(readings.signalList().first(), 3);
	});
}

void BreadboardGridPanel::showHistory()
{
	if (!checkRunReady()) return;
	m_simulator->setPaused(true);
	const TimedReadings readings(m_simulator, m_sketch);
	if (readings.signalList().isEmpty()) {
		showMessage(tr("There are no readings. Add an LED, a motor, a voltmeter, a buzzer or an oscilloscope to follow"));
		return;
	}
	QPointer<QWidget> focus = QApplication::focusWidget();
	TimedReadingsDialog dialog(readings, int(m_simulator->currentStep()), tr("%1 readings.csv").arg(sketchTitle()), window());
	dialog.exec();
	if (focus != nullptr) focus->setFocus(Qt::OtherFocusReason);
	const QString file = dialog.savedFile();
	if (!file.isEmpty()) showMessage(tr("Saved %1").arg(QDir::toNativeSeparators(file)));
}

void BreadboardGridPanel::showReading()
{
	ConnectorItem * connector = currentConnector();
	showMessage(m_reader.reading(connector, connector == nullptr ? QString() : m_model->connectorName(connector), currentPart()));
}

void BreadboardGridPanel::usePart()
{
	if (m_sketch == nullptr || !checkFree()) return;
	auto isKnob = [](ItemBase * part) { return !part->getProperty(KnobStatus).isEmpty(); };
	auto isUsable = [isKnob](ItemBase * part) { return part != nullptr && (isKnob(part) || !part->getProperty(SwitchStatus).isEmpty()); };
	ItemBase * part = currentPart();
	if (!isUsable(part)) {
		// with only one in the sketch, it can be used from anywhere
		QList<ItemBase *> usable;
		Q_FOREACH (ItemBase * other, CircuitText::parts(m_sketch)) if (isUsable(other)) usable << other;
		if (usable.count() != 1) {
			showMessage(usable.isEmpty() ? tr("This sketch has no button, switch or potentiometer that can be used")
										 : tr("Go to a button, switch or potentiometer first, then press U"));
			return;
		}
		part = usable.first();
	}

	const QString name = BreadboardGridModel::partName(part);
	const bool running = m_reader.isRunning();
	if (isKnob(part)) {
		const QString before = part->getProperty(KnobStatus);
		QString digits = before;
		digits.remove('%');
		const QPointer<ItemBase> pointer(part);
		bool ok = false;
		const int percent = QInputDialog::getInt(this, tr("Turn %1").arg(name), tr("Position of %1, 0 to 100 percent:").arg(name), qRound(digits.trimmed().toDouble()), 0, 100, 10, &ok);
		m_view->setFocus(Qt::OtherFocusReason);
		if (!ok || pointer.isNull()) return;
		const QString after = QString("%1%").arg(percent);
		if (after == before) return;
		m_justUsed = running;
		m_sketch->setProp(part, KnobStatus, ItemBase::translatePropertyName(KnobStatus), before, after, true);
		if (!running) showMessage(tr("%1 is at %2 percent. Press X to run the simulator.").arg(name).arg(percent));
		return;
	}
	const bool press = part->getProperty(SwitchStatus).compare(SwitchReleased, Qt::CaseInsensitive) == 0;
	selectOnly(part);
	m_justUsed = running;
	Q_EMIT swapPartRequested(SwitchStatus, press ? SwitchPressed : SwitchReleased);
	if (m_undoStack != nullptr && m_undoStack->index() > 0) {
		m_deleteNames.insert(m_undoStack->command(m_undoStack->index() - 1), press ? tr("press %1").arg(name) : tr("release %1").arg(name));
	}
	if (!running) showMessage((press ? tr("%1 is pressed. Press X to run the simulator.") : tr("%1 is released. Press X to run the simulator.")).arg(name));
}

void BreadboardGridPanel::deleteHere()
{
	if (!checkFree()) return;
	const QModelIndex index = m_view->currentIndex();
	const QList<ItemBase *> items = m_model->partsAt(index) + m_model->wiresAt(index);
	if (items.isEmpty()) {
		showMessage(tr("There is nothing in this hole to delete"));
		return;
	}
	if (items.count() == 1) {
		deleteItem(items.first());
		return;
	}
	QMenu menu(this);
	Q_FOREACH (ItemBase * item, items) {
		const QPointer<ItemBase> pointer(item);
		const bool isWire = item->itemType() == ModelPart::Wire;
		menu.addAction(tr("Delete %1").arg(isWire ? m_model->wireName(item) : BreadboardGridModel::partName(item)), this, [this, pointer]() { deleteItem(pointer); });
	}
	menu.setActiveAction(menu.actions().first());
	menu.exec(m_view->viewport()->mapToGlobal(m_view->visualRect(index).bottomLeft()));
}

void BreadboardGridPanel::deleteItem(ItemBase * item)
{
	if (item == nullptr || m_sketch == nullptr) return;
	const bool isWire = item->itemType() == ModelPart::Wire;
	const QString name = isWire ? m_model->wireName(item) : tr("%1, %2", "part label, part title").arg(BreadboardGridModel::partName(item), item->title());
	const QPointer<QWidget> focus = QApplication::focusWidget();

	// wires that only belong to the other views are in the scene but hidden
	auto countWires = [this]() {
		QSet<QGraphicsItem *> wires;
		Q_FOREACH (QGraphicsItem * other, m_sketch->scene()->items()) {
			auto * wire = dynamic_cast<ItemBase *>(other);
			if (wire != nullptr && wire->itemType() == ModelPart::Wire && wire->isVisible() && !wire->getRatsnest()) wires.insert(other);
		}
		return wires.count();
	};
	const int wiresBefore = countWires();
	const int undoCountBefore = (m_undoStack != nullptr) ? m_undoStack->index() : 0;
	m_changing = true;
	if (!m_sketch->deletePart(item)) {
		m_changing = false;
		showMessage(tr("%1 is locked").arg(name));
		return;
	}
	QTimer::singleShot(DeleteDelay, this, [=, this]() {
		m_changing = false;
		if (m_undoStack != nullptr && m_undoStack->index() > undoCountBefore) {
			m_deleteNames.insert(m_undoStack->command(m_undoStack->index() - 1), tr("Delete %1").arg(name));
		}
		refresh();
		if (focus != nullptr) focus->setFocus(Qt::OtherFocusReason);
		const int wires = wiresBefore - countWires();
		if (!isWire && wires > 0) showMessage(tr("Deleted %1, and the wires on its pins").arg(name));
		else showMessage(tr("Deleted %1").arg(name));
	});
}

void BreadboardGridPanel::showMenu()
{
	const QModelIndex index = m_view->currentIndex();
	if (!index.isValid()) return;
	const QList<ItemBase *> parts = m_model->partsAt(index);
	const bool used = m_model->isUsed(index);

	QMenu menu(this);
	auto add = [&menu, this](const QString & text, const QString & key, auto action) {
		QAction * item = menu.addAction(key.isEmpty() ? text : text + "\t" + key);
		connect(item, &QAction::triggered, this, action);
	};
	// run the commands after the menu has closed, so that focus is back in the grid
	auto later = [this](auto action) { return [this, action]() { QTimer::singleShot(0, this, action); }; };
	if (!parts.isEmpty()) {
		const QString name = BreadboardGridModel::partName(parts.first());
		add(tr("&Move %1").arg(name), tr("M"), later([this]() { pickUp(0); }));
		add(tr("&Rotate %1").arg(name), tr("R"), later([this]() { pickUp(1); }));
		add(tr("&Edit values of %1").arg(name), tr("E"), later([this]() { editPart(); }));
	}
	if (used) add(tr("&Delete"), tr("Delete"), later([this]() { deleteHere(); }));
	add(tr("Start a &wire here"), tr("W"), later([this]() { wireHere(); }));
	if (!m_model->wiresAt(index).isEmpty()) add(tr("Wire c&olor..."), tr("K"), later([this]() { chooseColor(); }));
	add(tr("&Place a part here..."), tr("P"), later([this]() { choosePart(); }));
	add(tr("Make a new part..."), QString(), later([this]() { Q_EMIT makePartRequested(); }));
	menu.addSeparator();
	add(tr("Hole deta&ils"), tr("I"), later([this]() { showMessage(m_model->details(m_view->currentIndex())); }));
	add(tr("&Connections"), tr("C"), later([this]() { showMessage(m_model->connections(m_view->currentIndex())); }));
	add(tr("Parts &list"), tr("L"), later([this]() { Q_EMIT m_view->partsListRequested(); }));
	menu.addSeparator();
	add(tr("Circui&t report..."), tr("T"), later([this]() { showReport(); }));
	add(tr("Arrange parts on the circuit board..."), QString(), later([this]() { Q_EMIT arrangePartsRequested(); }));
	add(tr("Make a circuit board..."), QString(), later([this]() { Q_EMIT makePcbRequested(); }));
	add(tr("PCB report..."), tr("Shift+T"), later([this]() { showPcbReport(); }));
	add(tr("Save files for a board maker..."), QString(), later([this]() { Q_EMIT boardFilesRequested(); }));
	add(tr("Next build &step"), tr("S"), later([this]() { goToStep(1); }));
	add(tr("&Build instructions..."), QString(), later([this]() { showInstructions(); }));
	if (m_simulator != nullptr) {
		menu.addSeparator();
		const bool running = m_simulator->isSimulating();
		const bool timed = running && m_simulator->isTimed();
		add(running ? tr("Stop the simulator") : tr("Run the simulator"), tr("X"), later([this]() { toggleSimulator(); }));
		if (!timed) add(tr("Run the simulator over time"), tr("Shift+X"), later([this]() { toggleTimedRun(); }));
		else {
			add(m_simulator->isPlaying() ? tr("Pause") : tr("Play"), tr("Space"), later([this]() { togglePause(); }));
			add(tr("One step forward"), tr("."), later([this]() { goToTimeStep(1); }));
			add(tr("One step back"), tr(","), later([this]() { goToTimeStep(-1); }));
			add(tr("Next time something switches"), tr("J"), later([this]() { goToSwitch(1); }));
			add(tr("Readings over time..."), tr("H"), later([this]() { showHistory(); }));
		}
		if (running) {
			add(tr("What the circuit is doing"), tr("Q"), later([this]() { showMessage(m_reader.summary(channelsNow())); }));
			add(tr("Voltage and current here"), tr("V"), later([this]() { showReading(); }));
		}
		add(tr("Press or turn"), tr("U"), later([this]() { usePart(); }));
		menu.addSeparator();
	}
	add(tr("&Go to hole..."), QKeySequence(Qt::CTRL | Qt::Key_G).toString(QKeySequence::NativeText), later([this]() { m_view->goToHole(); }));
	add(tr("Speech and sound settin&gs..."), QString(), later([this]() { showSpeechSettings(); }));
	add(tr("&Keyboard help"), QKeySequence(Qt::Key_F1).toString(QKeySequence::NativeText), later([this]() { Q_EMIT helpRequested(); }));
	menu.setActiveAction(menu.actions().first());
	menu.exec(m_view->viewport()->mapToGlobal(m_view->visualRect(index).bottomLeft()));
	m_view->setFocus(Qt::OtherFocusReason);
}

QString BreadboardGridPanel::commandName(int index) const
{
	return m_deleteNames.value(m_undoStack->command(index), m_undoStack->text(index));
}

void BreadboardGridPanel::undoIndexChanged(int index)
{
	m_refreshTimer.start();
	const int before = m_undoIndex;
	const bool sameCount = m_undoStack != nullptr && m_undoStack->count() == m_undoCount;
	m_undoIndex = index;
	m_undoCount = (m_undoStack != nullptr) ? m_undoStack->count() : 0;
	// after an undo, a new command can take the place of the one undone
	const bool isUndo = sameCount && index < before;
	const bool isRedo = sameCount && index > before && m_nextRedo != nullptr && m_undoStack->command(before) == m_nextRedo;
	m_nextRedo = (m_undoStack != nullptr && index < m_undoCount) ? m_undoStack->command(index) : nullptr;
	// a new command may have the address of one that was thrown away
	if (!isUndo && !isRedo && m_undoStack != nullptr && index > 0) m_deleteNames.remove(m_undoStack->command(index - 1));
	if (m_changing || m_undoStack == nullptr || !isVisible()) return;

	// what is being held may no longer fit the sketch
	const bool wasHolding = isHolding();
	const bool wasWiring = isWiring();
	stopWiring();
	if (wasHolding) stopHolding();

	QString message;
	if (isUndo) message = tr("Undone: %1").arg(commandName(index));
	else if (isRedo) message = tr("Redone: %1").arg(commandName(index - 1));
	else if (wasHolding) message = tr("The sketch changed, so the part you were holding was put back");
	if (wasWiring) message = tr("%1. The wire you were drawing was cancelled").arg(message.isEmpty() ? tr("The sketch changed") : message);
	if (message.isEmpty() || !(m_view->hasFocus() || m_parts->hasFocus())) return;
	QTimer::singleShot(0, this, [this, message]() { showMessage(message); });
}

bool BreadboardGridPanel::eventFilter(QObject * object, QEvent * event)
{
	if (object == m_parts && event->type() == QEvent::FocusIn && m_parts->currentItem() == nullptr) {
		// Qt would go to the first part without selecting it, and it would be read as not selected
		m_parts->setCurrentItem(m_parts->topLevelItem(0));
	}
	if (object == m_parts && (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
		auto * keyEvent = static_cast<QKeyEvent *>(event);
		const bool isDelete = keyEvent->key() == Qt::Key_Delete || keyEvent->key() == Qt::Key_Backspace;
		if (isDelete && keyEvent->modifiers() == Qt::NoModifier) {
			// otherwise this would delete whatever is selected in the picture
			event->accept();
			if (event->type() == QEvent::ShortcutOverride) return true;
			QTreeWidgetItem * item = m_parts->currentItem();
			if (item != nullptr && item->parent() != nullptr) item = item->parent();
			if (item == nullptr || !checkFree()) return true;
			deleteItem(qobject_cast<ItemBase *>(item->data(0, Qt::UserRole).value<QPointer<QObject>>().data()));
			return true;
		}
		const int key = keyEvent->key();
		if (keyEvent->modifiers() == Qt::NoModifier && (key == Qt::Key_W || key == Qt::Key_E || key == Qt::Key_V || key == Qt::Key_U || (isWiring() && (key == Qt::Key_K || key == Qt::Key_Escape)))) {
			event->accept();
			if (event->type() == QEvent::ShortcutOverride) return true;
			if (key == Qt::Key_W) wireHere();
			else if (key == Qt::Key_E) editPart();
			else if (key == Qt::Key_V) showReading();
			else if (key == Qt::Key_U) usePart();
			else if (key == Qt::Key_K) chooseColor();
			else {
				stopWiring();
				showMessage(tr("Cancelled. Nothing was changed."));
			}
			return true;
		}
	}
	return QWidget::eventFilter(object, event);
}
