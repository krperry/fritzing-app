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

#include "partarrangement.h"

#include "breadboardgridmodel.h"
#include "pcbtext.h"
#include "commands.h"
#include "connectors/connectoritem.h"
#include "items/itembase.h"
#include "items/jumperitem.h"
#include "items/partlabel.h"
#include "items/moduleidnames.h"
#include "items/tracewire.h"
#include "items/via.h"
#include "sketch/pcbsketchwidget.h"
#include "utils/graphicsutils.h"

#include <QHash>
#include <QUndoStack>

#include <algorithm>
#include <cmath>

static constexpr double SmallestGap = 2;		// millimeters between parts
static constexpr double MostSpread = 1.5;		// more would make the traces long

static double toMM(double sceneUnits) { return GraphicsUtils::pixels2mm(sceneUnits, GraphicsUtils::SVGDPI); }
static double toScene(double mm) { return GraphicsUtils::mm2pixels(mm); }
static QString number(double value) { return QString::number(std::round(value * 10) / 10); }

// what the autorouter made, and can make again
static bool isRouted(ItemBase * item, PCBSketchWidget * pcb)
{
	if (auto * via = dynamic_cast<Via *>(item)) return via->getAutoroutable();
	if (auto * jumper = dynamic_cast<JumperItem *>(item)) return jumper->getAutoroutable();
	auto * wire = dynamic_cast<TraceWire *>(item);
	return wire != nullptr && wire->isTraceType(pcb->getTraceFlag()) && wire->getAutoroutable();
}

PartArrangement::PartArrangement(PCBSketchWidget * pcb, const PcbText & text) : m_pcb(pcb)
{
	const QStringList wrong = text.problemsBeforeArranging();
	if (!wrong.isEmpty()) {
		m_problem = wrong.join("\n");
		return;
	}
	m_board = pcb->findBoard().first();
	m_oldSize = QSizeF(m_board->modelPart()->localProp("width").toDouble(), m_board->modelPart()->localProp("height").toDouble());
	if (!m_board->moduleID().endsWith(ModuleIDNames::RectanglePCBModuleIDName) || m_oldSize.isEmpty() || !m_board->transform().isIdentity()) {
		m_problem = tr("The board has its own shape. Fritzing can only arrange parts on a plain rectangular board.");
		return;
	}
	m_corner = m_board->pos();

	QHash<ConnectorItem *, int> nets;
	int count = 0;
	Q_FOREACH (const QList<ConnectorItem *> & net, text.nets()) {
		Q_FOREACH (ConnectorItem * pin, net) nets.insert(pin, count);
		count++;
	}

	auto add = [this](ItemBase * item, bool fixed) {
		const QRectF rect = PcbText::partRect(item);
		BoardArranger::Part part;
		part.size = QSizeF(toMM(rect.width()), toMM(rect.height()));
		part.center = QPointF(toMM(rect.center().x() - m_corner.x()), toMM(rect.center().y() - m_corner.y()));
		part.fixed = fixed;
		m_items.append(item);
		m_before.parts.append(part);
		return rect.center();
	};
	Q_FOREACH (ItemBase * item, text.parts()) {
		if (isRouted(item, pcb)) continue;
		const QList<ConnectorItem *> pins = BreadboardGridModel::pinsInOrder(item);
		const QPointF center = add(item, item->moveLock() || pins.isEmpty());
		if (item->moveLock()) m_locked++;
		BoardArranger::Part & part = m_before.parts.last();
		part.turnable = item->rotationAllowed();
		Q_FOREACH (ConnectorItem * pin, pins) {
			const QPointF pos = pin->sceneAdjustedTerminalPoint(nullptr) - center;
			part.pins.append(BoardArranger::Pin { QPointF(toMM(pos.x()), toMM(pos.y())), nets.value(pin, -1) });
		}
	}

	// other things on the board stay where they are
	Q_FOREACH (QGraphicsItem * item, pcb->scene()->items()) {
		auto * other = dynamic_cast<ItemBase *>(item);
		if (other == nullptr || other != other->layerKinChief() || other == m_board || m_items.contains(other) || !other->isEverVisible()) continue;
		if (isRouted(other, pcb)) continue;
		if (auto * wire = dynamic_cast<TraceWire *>(other)) {
			if (!wire->isTraceType(pcb->getTraceFlag())) continue;
			m_problem = tr("Some traces are set not to be changed by the autorouter, so the parts they join cannot be moved.");
			return;
		}
		if (other->itemType() == ModelPart::CopperFill) {
			m_problem = tr("The board has a copper fill. Remove it before arranging the parts.");
			return;
		}
		if (other->itemType() == ModelPart::Hole || other->itemType() == ModelPart::Via || other->itemType() == ModelPart::Logo) add(other, true);
	}
}

// boards are made in half millimeters
static QSizeF roundedUp(const QSizeF & size)
{
	return QSizeF(std::ceil(size.width() * 2) / 2, std::ceil(size.height() * 2) / 2);
}

QSizeF PartArrangement::smallestSize() const
{
	BoardArranger arranger = m_before;
	arranger.gap = SmallestGap;
	return arranger.arrange() ? roundedUp(arranger.boardSize()) : QSizeF();
}

bool PartArrangement::find(double gap)
{
	if (!m_problem.isEmpty()) return false;
	m_after = m_before;
	m_after.gap = gap;
	m_after.largest = m_wanted;
	if (!m_after.arrange()) {
		// it looks in a different way if there is no limit
		m_after.largest = QSizeF();
		if (!m_wanted.isValid() || !m_after.arrange()) return false;
		const QSizeF size = roundedUp(m_after.boardSize());
		if (size.width() > m_wanted.width() || size.height() > m_wanted.height()) return false;
	}
	m_sides.clear();
	for (int i = 0; i < m_after.parts.count(); i++) m_sides << m_after.sideOf(i);
	if (m_wanted.isValid()) spread();
	m_newSize = m_wanted.isValid() ? m_wanted : roundedUp(m_after.boardSize());
	m_after.moveToSides(m_newSize, m_sides);
	return !m_after.hasOverlaps();
}

QList<ItemBase *> PartArrangement::movableParts() const
{
	QList<ItemBase *> result;
	for (int i = 0; i < m_items.count(); i++) if (!m_before.parts.at(i).fixed) result << m_items.at(i);
	return result;
}

void PartArrangement::setAtEdge(const QList<ItemBase *> & parts)
{
	for (int i = 0; i < m_items.count(); i++) m_before.parts[i].atEdge = parts.contains(m_items.at(i));
}

QStringList PartArrangement::edgeLines() const
{
	QStringList result;
	for (int i = 0; i < m_items.count(); i++) {
		if (!m_after.parts.at(i).atEdge) continue;
		const QString name = BreadboardGridModel::partName(m_items.at(i));
		switch (m_sides.at(i)) {
		case BoardArranger::Left: result << tr("%1 is at the left edge.").arg(name); break;
		case BoardArranger::Right: result << tr("%1 is at the right edge.").arg(name); break;
		case BoardArranger::Top: result << tr("%1 is at the top edge.").arg(name); break;
		case BoardArranger::Bottom: result << tr("%1 is at the bottom edge.").arg(name); break;
		default: break;
		}
	}
	return result;
}

void PartArrangement::spread()
{
	// Use some of the room that is left over, and put the parts in the middle.
	// Moving everything apart by the same amount cannot make parts touch.
	QRectF used;
	for (const BoardArranger::Part & part : m_after.parts) {
		if (part.fixed) return;
		const QSizeF size = part.turns % 2 != 0 ? part.size.transposed() : part.size;
		used |= QRectF(part.center - QPointF(size.width() / 2, size.height() / 2), size);
	}
	if (used.isEmpty()) return;
	const double x = std::clamp((m_wanted.width() - 2 * m_after.gap) / used.width(), 1.0, MostSpread);
	const double y = std::clamp((m_wanted.height() - 2 * m_after.gap) / used.height(), 1.0, MostSpread);
	const QPointF middle(m_wanted.width() / 2, m_wanted.height() / 2);
	for (BoardArranger::Part & part : m_after.parts) {
		const QPointF from = part.center - used.center();
		part.center = middle + QPointF(from.x() * x, from.y() * y);
	}
}

void PartArrangement::apply(QUndoStack * undoStack)
{
	undoStack->beginMacro(tr("Arrange parts"));

	m_pcb->scene()->clearSelection();
	QSet<ItemBase *> routed;
	Q_FOREACH (QGraphicsItem * item, m_pcb->scene()->items()) {
		auto * itemBase = dynamic_cast<ItemBase *>(item);
		if (itemBase != nullptr && isRouted(itemBase, m_pcb)) routed.insert(itemBase->layerKinChief());
	}
	m_pcb->deleteItems(routed);

	// parts stick to the board under them, so it has to be there first
	const QSizeF biggest = m_oldSize.expandedTo(m_newSize);
	auto resize = [&](const QSizeF & from, const QSizeF & to) {
		if (from != to) undoStack->push(new ResizeBoardCommand(m_pcb, m_board->id(), from.width(), from.height(), to.width(), to.height(), nullptr));
	};
	resize(m_oldSize, biggest);
	for (int i = 0; i < m_items.count(); i++) {
		const BoardArranger::Part & part = m_after.parts.at(i);
		if (part.fixed) continue;
		const QPointF pin = part.center + BoardArranger::turned(part.pins.first().pos, part.turns);
		const QString id = BreadboardGridModel::pinsInOrder(m_items.at(i)).first()->connectorSharedID();
		m_pcb->movePart(m_items.at(i), part.turns * 90, id, m_corner + QPointF(toScene(pin.x()), toScene(pin.y())), {});
	}
	resize(biggest, m_newSize);
	placeLabels(undoStack);
	m_pcb->scene()->clearSelection();

	undoStack->endMacro();
}

void PartArrangement::placeLabels(QUndoStack * undoStack)
{
	// a part's name is printed on the board, so keep it off the pads and inside the edge
	const QRectF board(m_corner, QSizeF(toScene(m_newSize.width()), toScene(m_newSize.height())));
	QList<QRectF> pads, bodies, labels;
	Q_FOREACH (ItemBase * item, m_items) {
		bodies << PcbText::partRect(item);
		Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(item)) pads << pin->sceneBoundingRect();
	}
	auto area = [](const QRectF & a, const QRectF & b) {
		const QRectF both = a & b;
		return both.width() * both.height();
	};

	for (int i = 0; i < m_items.count(); i++) {
		PartLabel * label = m_items.at(i)->partLabel();
		if (label == nullptr || !label->isVisible()) continue;
		if (m_after.parts.at(i).fixed) {
			labels << label->sceneBoundingRect();
			continue;
		}
		const int turns = m_after.parts.at(i).turns;
		if (turns != 0) undoStack->push(new RotateFlipLabelCommand(m_pcb, m_items.at(i)->id(), 360 - turns * 90, Qt::Orientations(), nullptr));		// upright again

		const QRectF now = label->sceneBoundingRect();
		const QRectF body = bodies.at(i);
		QRectF best = now;
		double bestCost = 1e18;
		const double step = toScene(0.5);
		for (double y = body.top() - now.height() - step; y <= body.bottom() + step; y += step) {
			for (double x = body.left() - now.width() - step; x <= body.right() + step; x += step) {
				const QRectF there(QPointF(x, y), now.size());
				double cost = 100 * (there.width() * there.height() - area(there, board));
				for (const QRectF & pad : pads) cost += 50 * area(there, pad);
				for (const QRectF & other : labels) cost += 20 * area(there, other);
				for (int j = 0; j < bodies.count(); j++) cost += (j == i ? 1 : 5) * area(there, bodies.at(j));
				cost += 0.1 * QLineF(there.center(), body.center()).length();
				if (cost >= bestCost) continue;
				bestCost = cost;
				best = there;
			}
		}
		labels << best;
		const QPointF move = best.topLeft() - now.topLeft();
		undoStack->push(new MoveLabelCommand(m_pcb, m_items.at(i)->id(), label->pos(), label->getOffset(), label->pos() + move, label->getOffset() + move, nullptr));
	}
}

QString PartArrangement::summary() const
{
	QStringList lines;
	const int percent = int(std::round(100 * m_newSize.width() * m_newSize.height() / (m_oldSize.width() * m_oldSize.height())));
	if (m_newSize == m_oldSize) lines << tr("The board is still %1 by %2 millimeters.").arg(number(m_oldSize.width()), number(m_oldSize.height()));
	else lines << tr("The board is now %1 by %2 millimeters. It was %3 by %4. That is %5 percent of the area it had.")
		.arg(number(m_newSize.width()), number(m_newSize.height()), number(m_oldSize.width()), number(m_oldSize.height())).arg(percent);
	lines << tr("Straight lines between connected pins now add up to %1 millimeters. They were %2.").arg(std::round(m_after.connectionLength())).arg(std::round(m_before.connectionLength()));
	if (m_locked > 0) lines << tr("Locked parts that did not move: %1.").arg(m_locked);
	lines << edgeLines();
	return lines.join("\n");
}
