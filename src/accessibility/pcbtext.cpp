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

#include "pcbtext.h"

#include "breadboardgridmodel.h"
#include "circuittext.h"
#include "connectors/connectoritem.h"
#include "items/paletteitem.h"
#include "items/resizableboard.h"
#include "items/wire.h"
#include "model/modelpart.h"
#include "sketch/pcbsketchwidget.h"
#include "utils/graphicsutils.h"

#include <QGraphicsScene>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <cmath>

static constexpr double SmallestOverlap = 0.2;		// mm; part outlines often touch

static double toMM(double sceneUnits)
{
	return GraphicsUtils::pixels2mm(sceneUnits, GraphicsUtils::SVGDPI);
}

static QString mm(double sceneUnits)
{
	const double value = std::round(toMM(sceneUnits) * 10) / 10;
	return QString::number(value == 0 ? 0 : value);		// not "-0"
}

PcbText::PcbText(PCBSketchWidget * pcb, SketchWidget * breadboard) : m_pcb(pcb)
{
	if (pcb == nullptr) return;
	m_boards = pcb->findBoard();
	if (m_boards.count() == 1) m_board = m_boards.first()->sceneBoundingRect();
	collectParts(breadboard);
	collectNets();
}

void PcbText::collectParts(SketchWidget * breadboard)
{
	QSet<long> onPcb;
	Q_FOREACH (ItemBase * part, CircuitText::parts(m_pcb)) {
		if (part != part->layerKinChief()) continue;
		if (part->itemType() != ModelPart::Part && part->itemType() != ModelPart::Jumper) continue;
		if (Board::isBoard(part)) continue;
		m_parts.append(part);
		onPcb.insert(part->id());
	}
	if (m_pcb->viewID() == ViewLayer::SchematicView) {
		// such as ground and power symbols, which are only in this view
		Q_FOREACH (QGraphicsItem * item, m_pcb->scene()->items()) {
			auto * symbol = dynamic_cast<PaletteItem *>(item);
			if (symbol == nullptr || symbol->itemType() != ModelPart::Symbol || symbol != symbol->layerKinChief() || !symbol->isEverVisible()) continue;
			m_parts.append(symbol);
		}
	}
	Q_FOREACH (ItemBase * part, CircuitText::parts(breadboard)) {
		if (part->itemType() != ModelPart::Part || onPcb.contains(part->id())) continue;
		const QString family = part->family().toLower();
		const bool isTester = family.contains("oscilloscope") || family.contains("multimeter");		// not part of the circuit
		(isTester ? m_testers : m_withoutShape).append(part);
	}
}

void PcbText::collectNets()
{
	const ViewGeometry::WireFlags all = ViewGeometry::RatsnestFlag | ViewGeometry::NormalFlag | ViewGeometry::PCBTraceFlag | ViewGeometry::SchematicTraceFlag;
	const ViewGeometry::WireFlags notCopper = all ^ m_pcb->getTraceFlag();

	QSet<ConnectorItem *> partPins;
	Q_FOREACH (ItemBase * part, m_parts) {
		Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) partPins.insert(pin);
	}
	// what is joined to a pin, leaving out some kinds of wire
	auto joined = [](ConnectorItem * pin, ViewGeometry::WireFlags without) {
		QList<ConnectorItem *> items { pin };
		ConnectorItem::collectEqualPotential(items, true, without);
		return QSet<ConnectorItem *>(items.begin(), items.end());
	};

	QSet<ConnectorItem *> done;
	Q_FOREACH (ItemBase * part, m_parts) {
		Q_FOREACH (ConnectorItem * first, BreadboardGridModel::pinsInOrder(part)) {
			if (done.contains(first)) continue;
			// the breadboard's wires are in this view too, but are not shown
			QList<ConnectorItem *> pins;
			const QSet<ConnectorItem *> net = joined(first, ViewGeometry::RatsnestFlag);
			Q_FOREACH (ItemBase * other, m_parts) {
				Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(other)) if (net.contains(pin)) pins.append(pin);
			}
			Q_FOREACH (ConnectorItem * pin, pins) done.insert(pin);

			auto split = [&](ViewGeometry::WireFlags without) {
				QList<QList<ConnectorItem *>> pieces;
				QSet<ConnectorItem *> placed;
				Q_FOREACH (ConnectorItem * pin, pins) {
					if (placed.contains(pin)) continue;
					const QSet<ConnectorItem *> together = joined(pin, without);
					QList<ConnectorItem *> piece;
					Q_FOREACH (ConnectorItem * other, pins) {
						if (placed.contains(other) || (other != pin && !together.contains(other))) continue;
						placed.insert(other);
						piece.append(other);
					}
					pieces.append(piece);
				}
				return pieces;
			};
			Net result;
			result.needed = split(all).count() - 1;		// some pins are joined inside their part
			if (result.needed < 1) continue;
			result.pieces = split(notCopper);
			m_needed += result.needed;
			m_finished += result.needed - (result.pieces.count() - 1);
			m_nets.append(result);
		}
	}
}

QRectF PcbText::partRect(ItemBase * part)
{
	QRectF rect = part->sceneBoundingRect();
	Q_FOREACH (ItemBase * layer, part->layerKin()) {
		if (layer->isEverVisible()) rect |= layer->sceneBoundingRect();
	}
	return rect;
}

bool PcbText::isOnBoard(ItemBase * part) const
{
	// the body of a socket may stick out, but not its pads
	Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
		if (!m_board.contains(pin->sceneBoundingRect())) return false;
	}
	return true;
}

QString PcbText::titleOf(ItemBase * part)
{
	QStringList result;
	if (!part->instanceTitle().isEmpty()) result << part->instanceTitle();
	result << part->title();
	const QString package = part->prop("package");
	if (!package.isEmpty() && !part->title().contains(package, Qt::CaseInsensitive)) result << tr("package %1").arg(package);
	return result.join(", ");
}

QString PcbText::namesOf(const QList<ConnectorItem *> & pins)
{
	QStringList names;
	Q_FOREACH (ConnectorItem * pin, pins) {
		names << tr("%1 %2", "part label, pin name").arg(BreadboardGridModel::partName(pin->attachedTo()->layerKinChief()), BreadboardGridModel::pinName(pin));
	}
	names.removeDuplicates();
	return names.join(", ");
}

QList<QList<ConnectorItem *>> PcbText::nets() const
{
	QList<QList<ConnectorItem *>> result;
	for (const Net & net : m_nets) {
		QList<ConnectorItem *> pins;
		for (const QList<ConnectorItem *> & piece : net.pieces) pins << piece;
		result << pins;
	}
	return result;
}

QStringList PcbText::missingShapes() const
{
	QStringList result;
	Q_FOREACH (ItemBase * part, m_withoutShape) {
		result << tr("%1 has no circuit board shape, so it cannot be on the board.").arg(BreadboardGridModel::partName(part));
	}
	return result;
}

QStringList PcbText::partProblems() const
{
	QStringList result;
	if (m_boards.count() != 1) return result;
	Q_FOREACH (ItemBase * part, m_parts) {
		if (isOnBoard(part)) continue;
		const QString name = BreadboardGridModel::partName(part);
		result << (m_board.intersects(partRect(part)) ? tr("%1 has pins past the edge of the board.").arg(name)
													  : tr("%1 is not on the board. It may not have fitted.").arg(name));
	}
	return result;
}

QStringList PcbText::unfinishedConnections() const
{
	QStringList result;
	for (const Net & net : m_nets) {
		if (net.pieces.count() < 2) continue;
		QStringList pieces;
		for (const QList<ConnectorItem *> & piece : net.pieces) pieces << namesOf(piece);
		result << tr("Not joined yet: %1.").arg(pieces.join(tr("; to ", "one group of pins to the next")));
	}
	return result;
}

QStringList PcbText::problems() const
{
	QStringList result = problemsBeforeRouting();
	if (m_finished < m_needed) result << routedText();
	return result;
}

QStringList PcbText::problemsBeforeRouting() const
{
	return problemsBeforeArranging() + partProblems();
}

QStringList PcbText::problemsBeforeArranging() const
{
	QStringList result;
	if (m_boards.isEmpty()) result << tr("There is no circuit board in this sketch.");
	else if (m_boards.count() > 1) result << tr("There are %1 circuit boards. This report can only check a sketch with one.").arg(m_boards.count());
	if (m_parts.isEmpty()) result << tr("There are no parts on the board.");
	result << missingShapes();
	return result;
}

QStringList PcbText::overlaps() const
{
	QHash<ItemBase *, QList<ItemBase *>> under;
	for (int i = 0; i < m_parts.count(); i++) {
		for (int j = i + 1; j < m_parts.count(); j++) {
			ItemBase * a = m_parts.at(i), * b = m_parts.at(j);
			if (a->viewLayerPlacement() != b->viewLayerPlacement()) continue;
			const QRectF shared = partRect(a).intersected(partRect(b));
			if (toMM(shared.width()) < SmallestOverlap || toMM(shared.height()) < SmallestOverlap) continue;
			under[a].append(b);
			under[b].append(a);
		}
	}
	// one line for each part that is in the way, starting with the worst: an
	// Arduino that the board plugs into covers everything
	QStringList result;
	while (true) {
		ItemBase * worst = nullptr;
		Q_FOREACH (ItemBase * part, m_parts) {
			if (under.value(part).count() > (worst == nullptr ? 0 : under.value(worst).count())) worst = part;
		}
		if (worst == nullptr) return result;
		QStringList names;
		Q_FOREACH (ItemBase * other, under.take(worst)) {
			under[other].removeOne(worst);
			names << BreadboardGridModel::partName(other);
		}
		result << tr("The outline of %1 overlaps %2.").arg(BreadboardGridModel::partName(worst), names.join(", "));
	}
}

QStringList PcbText::withTraceNames(const QStringList & messages) const
{
	QStringList result = messages;
	Q_FOREACH (QGraphicsItem * item, m_pcb->scene()->items()) {
		auto * wire = dynamic_cast<Wire *>(item);
		if (wire == nullptr || !wire->isEverVisible() || !wire->getTrace()) continue;
		const QString name = QObject::tr("Part %1 '%2'").arg(wire->title(), wire->instanceTitle());		// as in DRC
		if (!std::any_of(messages.begin(), messages.end(), [&name](const QString & message) { return message.contains(name); })) continue;
		QList<Wire *> chain;
		QList<ConnectorItem *> ends;
		wire->collectChained(chain, ends);
		result.replaceInStrings(name, tr("The trace that joins %1").arg(namesOf(ends)));
	}
	result.removeDuplicates();		// a trace with bends is several wires
	return result;
}

QString PcbText::routedText() const
{
	return tr("%1 of %2 connections have copper traces.").arg(m_finished).arg(m_needed);
}

int PcbText::holeCount() const
{
	int count = 0;
	Q_FOREACH (QGraphicsItem * item, m_pcb->scene()->items()) {
		auto * hole = dynamic_cast<ItemBase *>(item);
		if (hole != nullptr && hole->itemType() == ModelPart::Hole && hole == hole->layerKinChief()) count++;
	}
	return count;
}

QString PcbText::boardText() const
{
	const QString layers = m_pcb->boardLayers() == 2 ? tr("copper on both sides") : tr("copper on the bottom only");
	QString result = tr("%1 millimeters wide and %2 millimeters high, with %3.").arg(mm(m_board.width()), mm(m_board.height()), layers);
	if (!m_boards.first()->modelPart()->localProp("height").isValid()) result += " " + tr("It has its own shape, so this is the size of the box around it.");
	const int holes = holeCount();
	result += " " + (holes == 0 ? tr("It has no mounting holes.") : holes == 1 ? tr("It has 1 mounting hole.") : tr("It has %1 mounting holes.").arg(holes));
	return result;
}

QStringList PcbText::partsList() const
{
	QStringList result;
	Q_FOREACH (ItemBase * part, m_parts) {
		const QRectF rect = partRect(part);
		QString line = tr("%1.").arg(titleOf(part));
		if (m_boards.count() == 1) {
			line += " " + tr("Center %1 from the left and %2 from the top.").arg(mm(rect.center().x() - m_board.left()), mm(rect.center().y() - m_board.top()));
		}
		line += " " + tr("Size %1 by %2.").arg(mm(rect.width()), mm(rect.height()));
		const QTransform turn = part->transform();
		const int degrees = (qRound(std::atan2(turn.m12(), turn.m11()) * 180 / M_PI) + 360) % 360;
		if (degrees != 0) line += " " + tr("Turned %1 degrees clockwise.").arg(degrees);
		if (part->viewLayerPlacement() == ViewLayer::NewBottom) line += " " + tr("On the bottom side.");
		result << line;
	}
	return result;
}

QString PcbText::report(const QString & title) const
{
	QStringList lines { tr("PCB report: %1").arg(title), QString() };
	if (m_pcb == nullptr) return lines.join("\n");

	const QStringList wrong = problems();
	lines << tr("Problems:");
	if (wrong.isEmpty()) lines << tr("None found. Every part is on the board and every connection has copper. Run Design Rules Check as well: this report does not check if copper is too close together.");
	Q_FOREACH (const QString & problem, wrong) lines << "- " + problem;

	const QStringList unfinished = unfinishedConnections();
	if (!unfinished.isEmpty()) {
		lines << QString() << tr("Connections still to finish:");
		Q_FOREACH (const QString & text, unfinished) lines << "- " + text;
	}

	const QStringList close = overlaps();
	if (!close.isEmpty()) {
		lines << QString() << tr("Worth checking:");
		Q_FOREACH (const QString & text, close) lines << "- " + text;
	}

	if (m_boards.count() == 1) lines << QString() << tr("Board:") << boardText();
	if (wrong.isEmpty() && m_needed > 0) lines << routedText();

	if (!m_parts.isEmpty()) {
		lines << QString() << tr("Parts, in millimeters, seen from the top of the board:");
		Q_FOREACH (const QString & part, partsList()) lines << "- " + part;
	}
	if (!m_testers.isEmpty()) {
		QStringList names;
		Q_FOREACH (ItemBase * part, m_testers) names << BreadboardGridModel::partName(part);
		lines << QString() << tr("Left off the board because it is only for testing: %1.").arg(names.join(", "));
	}
	return lines.join("\n") + "\n";
}
