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

// The parts of SketchWidget that place, move and delete parts for the
// breadboard grid. They use the same code as dragging with the mouse.

#include "sketch/sketchwidget.h"

#include "accessibility/breadboardgridmodel.h"
#include "accessibility/heldpart.h"
#include "connectors/connectoritem.h"
#include "items/paletteitem.h"
#include "items/wire.h"
#include "model/modelpart.h"
#include "referencemodel/referencemodel.h"
#include "waitpushundostack.h"

static constexpr double BesideMargin = 18;		// scene units

static ConnectorItem * pinWithID(ItemBase * part, const QString & id)
{
	Q_FOREACH (ConnectorItem * pin, part->cachedConnectorItems()) {
		if (pin->connectorSharedID() == id) return pin;
	}
	return nullptr;
}

static HeldPart measure(ItemBase * part)
{
	HeldPart result;
	result.title = part->title();
	result.isBreadboard = part->itemType() == ModelPart::Breadboard;
	result.body = part->mapToScene(part->boundingRectWithoutLegs());
	Q_FOREACH (ConnectorItem * connector, BreadboardGridModel::pinsInOrder(part)) {
		HeldPin pin;
		pin.id = connector->connectorSharedID();
		pin.name = connector->connectorSharedName();
		pin.bus = connector->busID();
		pin.pos = connector->sceneAdjustedTerminalPoint(nullptr);
		pin.plugs = connector->connectorType() == Connector::Male;
		pin.bends = connector->hasRubberBandLeg();
		result.pins.append(pin);
	}
	return result;
}

// where the part has to go for its legs to reach the chosen holes evenly
static QPointF legOffset(ItemBase * part, const QHash<QString, ConnectorItem *> & legs)
{
	QPointF sum;
	for (auto it = legs.constBegin(); it != legs.constEnd(); ++it) {
		ConnectorItem * pin = pinWithID(part, it.key());
		if (pin != nullptr) sum += it.value()->sceneAdjustedTerminalPoint(nullptr) - pin->sceneAdjustedTerminalPoint(nullptr);
	}
	return sum / legs.count();
}

QList<ModelPart *> SketchWidget::findPlaceableParts(const QString & text)
{
	QList<ModelPart *> result;
	if (m_referenceModel == nullptr) return result;
	Q_FOREACH (ModelPart * part, m_referenceModel->search(text.simplified(), false)) {
		if (part->itemType() == ModelPart::Wire || part->itemType() == ModelPart::Note || part->itemType() == ModelPart::Ruler) continue;
		if (part->itemType() == ModelPart::Unknown || part->title().isEmpty()) continue;
		if (canDropModelPart(part)) result.append(part);
	}
	// parts with the same title come in a new order each time, unless they are sorted
	QHash<QString, int> first;
	for (int i = 0; i < result.count(); i++) if (!first.contains(result.at(i)->title())) first.insert(result.at(i)->title(), i);
	std::stable_sort(result.begin(), result.end(), [&first](ModelPart * a, ModelPart * b) {
		if (a->title() != b->title()) return first.value(a->title()) < first.value(b->title());
		return a->moduleID() < b->moduleID();
	});
	return result;
}

bool SketchWidget::measurePart(ModelPart * modelPart, HeldPart & part)
{
	if (!setDroppingItemAndOffset(QPoint(), QPointF(), modelPart)) return false;
	part = measure(m_droppingItem);
	killDroppingItem();
	return true;
}

HeldPart SketchWidget::measurePart(ItemBase * part)
{
	return measure(part);
}

ItemBase * SketchWidget::placePart(ModelPart * modelPart, double degrees, const QString & pinID, QPointF target, const QHash<QString, ConnectorItem *> & legs)
{
	const QRectF occupied = scene()->itemsBoundingRect();
	if (!setDroppingItemAndOffset(QPoint(), QPointF(), modelPart)) return nullptr;

	if (degrees != 0) m_droppingItem->rotateItem(degrees, false);

	QPointF offset;
	ConnectorItem * pin = pinWithID(m_droppingItem, pinID);
	if (!legs.isEmpty()) {
		offset = legOffset(m_droppingItem, legs);
	}
	else if (pin != nullptr) {
		offset = target - pin->sceneAdjustedTerminalPoint(nullptr);
	}
	else {
		// beside everything else
		offset = QPointF(occupied.left(), occupied.bottom() + BesideMargin) - m_droppingItem->sceneBoundingRect().topLeft();
	}
	m_droppingItem->setItemPos(m_droppingItem->pos() + offset);
	if (legs.isEmpty() && pin != nullptr) m_droppingItem->findConnectorsUnder();

	m_undoStack->beginMacro(tr("Add %1").arg(m_droppingItem->title()));
	const long id = placeDroppingItem(0);
	ItemBase * part = findItem(id);
	if (part != nullptr) bendLegs(part, legs);
	m_undoStack->endMacro();
	return part;
}

bool SketchWidget::movePart(ItemBase * part, double degrees, const QString & pinID, QPointF target, const QHash<QString, ConnectorItem *> & legs)
{
	if (part == nullptr || part->moveLock()) return false;

	scene()->clearSelection();
	part->setSelected(true);

	m_undoStack->beginMacro(tr("Move %1").arg(part->instanceTitle()));
	if (degrees != 0) rotateX(degrees, false, nullptr);

	ConnectorItem * pin = pinWithID(part, pinID);
	QPointF start = (pin != nullptr) ? pin->sceneAdjustedTerminalPoint(nullptr) : part->pos();
	if (!legs.isEmpty()) target = start + legOffset(part, legs);

	clearHoldingSelectItem();
	m_savedItems.clear();
	m_savedWires.clear();
	m_moveEventCount = 0;
	prepMove(nullptr, false, true);
	m_alignmentItem = nullptr;		// the hole decides the position, not the grid
	m_mousePressScenePos = start;
	moveItemsScene(target, false, false);
	m_moveEventCount++;
	checkMoved(false);
	m_moveEventCount = 0;

	bendLegs(part, legs);
	m_undoStack->endMacro();
	return true;
}

void SketchWidget::bendLegs(ItemBase * part, const QHash<QString, ConnectorItem *> & legs)
{
	for (auto it = legs.constBegin(); it != legs.constEnd(); ++it) {
		ConnectorItem * pin = pinWithID(part, it.key());
		if (pin == nullptr || !pin->hasRubberBandLeg()) continue;
		const int end = pin->leg().count() - 1;
		prepLegBendpointMove(pin, end, pin->mapToScene(pin->leg().at(end)), it.value()->sceneAdjustedTerminalPoint(nullptr), it.value(), true);
	}
}

bool SketchWidget::deletePart(ItemBase * part)
{
	if (part == nullptr || part->moveLock()) return false;
	scene()->clearSelection();
	part->setSelected(true);
	deleteSelected(nullptr, false);
	return true;
}

Wire * SketchWidget::connectWire(ConnectorItem * from, ConnectorItem * to, const QString & undoText)
{
	if (from == nullptr || to == nullptr || from == to) return nullptr;

	// the same commands as dragWireChanged, which draws a wire with the mouse
	auto * parentCommand = new QUndoCommand(undoText);
	auto * selectItemCommand = new SelectItemCommand(this, SelectItemCommand::NormalSelect, parentCommand);
	new CleanUpWiresCommand(this, CleanUpWiresCommand::UndoOnly, parentCommand);
	new CleanUpRatsnestsCommand(this, CleanUpWiresCommand::UndoOnly, parentCommand);
	const long id = createWire(from, to, getTraceFlag(), false, BaseCommand::CrossView, parentCommand);
	selectItemCommand->addRedo(id);
	if (!m_lastColorSelected.isEmpty()) {
		new WireColorChangeCommand(this, id, m_lastColorSelected, m_lastColorSelected, 1.0, 1.0, parentCommand);
	}
	new CleanUpRatsnestsCommand(this, CleanUpWiresCommand::RedoOnly, parentCommand);
	new CleanUpWiresCommand(this, CleanUpWiresCommand::RedoOnly, parentCommand);
	m_undoStack->push(parentCommand);
	return qobject_cast<Wire *>(findItem(id));
}

void SketchWidget::colorWire(Wire * wire, const QString & color)
{
	scene()->clearSelection();
	if (wire != nullptr) wire->setSelected(true);
	changeWireColor(color);
}

void SketchWidget::setKeyboardPreview(const QPolygonF & body, const QList<QPointF> & pins)
{
	m_keyboardPreviewBody = body;
	m_keyboardPreviewPins = pins;
	viewport()->update();
}
