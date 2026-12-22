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

#include "circuittext.h"

#include "connectors/connectoritem.h"
#include "items/paletteitem.h"
#include "items/wire.h"
#include "model/modelpart.h"
#include "sketch/sketchwidget.h"

#include <QMap>
#include <QSet>

#include <algorithm>

static constexpr int MaxPinsListed = 8;

static int buildRank(ItemBase * part)
{
	// low parts first, so that they are easier to reach
	const QString family = part->family().toLower();
	if (family == "resistor") return 0;
	if (family.contains("diode")) return 1;
	if (family.contains("led")) return 4;
	if (family.contains("switch")) return 3;
	if (family.contains("capacitor") || family.contains("transistor")) return 5;
	return BreadboardGridModel::pinsInOrder(part).count() > 4 ? 2 : 6;
}

CircuitText::CircuitText(SketchWidget * sketch)
{
	if (sketch == nullptr) return;
	Q_FOREACH (ItemBase * board, breadboards(sketch)) {
		m_boards.push_back(std::make_unique<BreadboardGridModel>());
		m_boards.back()->setBreadboard(board);
	}
	m_parts = parts(sketch);
	collectCables(sketch);
}

QList<ItemBase *> CircuitText::breadboards(SketchWidget * sketch)
{
	QList<ItemBase *> result;
	Q_FOREACH (QGraphicsItem * item, sketch->scene()->items()) {
		auto * part = dynamic_cast<PaletteItem *>(item);
		if (part != nullptr && part->itemType() == ModelPart::Breadboard) result.append(part);
	}
	std::sort(result.begin(), result.end(), [](ItemBase * a, ItemBase * b) { return a->id() < b->id(); });
	return result;
}

QList<ItemBase *> CircuitText::parts(SketchWidget * sketch)
{
	QList<ItemBase *> result;
	Q_FOREACH (QGraphicsItem * item, sketch->scene()->items()) {
		auto * part = dynamic_cast<PaletteItem *>(item);
		if (part == nullptr || !part->isEverVisible() || BreadboardGridModel::pinsInOrder(part).isEmpty()) continue;
		if (part->itemType() == ModelPart::Breadboard || part->itemType() == ModelPart::Symbol) continue;
		result.append(part);
	}
	std::sort(result.begin(), result.end(), [](ItemBase * a, ItemBase * b) {
		const int order = QString::localeAwareCompare(BreadboardGridModel::partName(a), BreadboardGridModel::partName(b));
		return order != 0 ? order < 0 : a->id() < b->id();
	});
	return result;
}

void CircuitText::collectCables(SketchWidget * sketch)
{
	QSet<Wire *> seen;
	Q_FOREACH (QGraphicsItem * item, sketch->scene()->items()) {
		auto * wire = dynamic_cast<Wire *>(item);
		if (wire == nullptr || !wire->isEverVisible() || wire->getRatsnest() || seen.contains(wire)) continue;

		// a wire with bends is several wires joined end to end
		QList<Wire *> chain;
		QList<ConnectorItem *> ends;
		wire->collectChained(chain, ends);
		seen.insert(wire);
		Q_FOREACH (Wire * other, chain) seen.insert(other);

		Cable cable;
		Q_FOREACH (ConnectorItem * end, ends) {
			if (cable.ends.contains(end)) continue;
			cable.ends.append(end);
			cable.power = cable.power || isPower(end->attachedTo());
		}
		if (cable.ends.count() < 2) {
			m_looseWires++;
			continue;
		}
		std::sort(cable.ends.begin(), cable.ends.end(), [this](ConnectorItem * a, ConnectorItem * b) {
			const QList<int> first = orderOf(a), second = orderOf(b);
			return first != second ? first < second : nameOf(a) < nameOf(b);
		});
		m_cables.append(cable);
	}
	std::sort(m_cables.begin(), m_cables.end(), [this](const Cable & a, const Cable & b) {
		auto key = [this](const Cable & cable) {
			ConnectorItem * hole = cable.ends.last();		// parts beside the breadboard sort first
			Q_FOREACH (ConnectorItem * end, cable.ends) {
				if (boardOf(end) != nullptr) {
					hole = end;
					break;
				}
			}
			return orderOf(hole);
		};
		const QList<int> first = key(a), second = key(b);
		return first != second ? first < second : nameOf(a.ends.last()) < nameOf(b.ends.last());
	});
}

bool CircuitText::isPower(ItemBase * part)
{
	const QString family = part->layerKinChief()->family().toLower();
	return family.contains("battery") || family.contains("voltage source") || family.contains("power plug") || family.contains("power supply");
}

const BreadboardGridModel * CircuitText::boardOf(ConnectorItem * hole) const
{
	for (const auto & board : m_boards) {
		if (board->indexOf(hole).isValid()) return board.get();
	}
	return nullptr;
}

ConnectorItem * CircuitText::holeOf(ConnectorItem * pin) const
{
	for (const QPointer<ConnectorItem> & other : pin->connectedToItems()) {
		if (other != nullptr && boardOf(other) != nullptr) return other;
	}
	return nullptr;
}

QList<int> CircuitText::orderOf(ConnectorItem * hole) const
{
	for (size_t i = 0; i < m_boards.size(); i++) {
		const QModelIndex index = m_boards.at(i)->indexOf(hole);
		if (index.isValid()) return { int(i), index.column(), index.row() };
	}
	return { -1, 0, 0 };
}

QString CircuitText::nameOf(ConnectorItem * connector) const
{
	const BreadboardGridModel * board = boardOf(connector);
	if (board == nullptr) {
		return tr("%1 %2", "part label, pin name").arg(BreadboardGridModel::partName(connector->attachedTo()->layerKinChief()), BreadboardGridModel::pinName(connector));
	}
	const QString name = board->connectorName(connector);
	if (m_boards.size() < 2) return name;
	return tr("%1 of %2", "hole name, breadboard label").arg(name, BreadboardGridModel::partName(board->breadboard()));
}

QString CircuitText::buildNameOf(ConnectorItem * end) const
{
	ConnectorItem * hole = (boardOf(end) == nullptr) ? holeOf(end) : nullptr;
	if (hole == nullptr) return nameOf(end);
	return tr("an empty hole joined to %1, where %2 is").arg(nameOf(hole), nameOf(end));
}

QStringList CircuitText::pinPlaces(ItemBase * part, QString & boardName) const
{
	QStringList result, longResult;
	QSet<const BreadboardGridModel *> boards;
	Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
		ConnectorItem * hole = holeOf(pin);
		if (hole == nullptr) continue;
		const BreadboardGridModel * board = boardOf(hole);
		boards.insert(board);
		result << tr("%1 in %2").arg(BreadboardGridModel::pinName(pin), board->connectorName(hole));
		longResult << tr("%1 in %2").arg(BreadboardGridModel::pinName(pin), nameOf(hole));
	}
	if (m_boards.size() < 2 || result.isEmpty()) return result;
	if (boards.count() > 1) return longResult;
	boardName = BreadboardGridModel::partName((*boards.constBegin())->breadboard());
	return result;
}

QString CircuitText::titleOf(ItemBase * part) const
{
	QStringList result { part->title() };
	Q_FOREACH (const QString & key, part->modelPart()->displayKeys()) {
		const QString value = part->prop(key);
		if (!value.isEmpty() && !result.first().contains(value, Qt::CaseInsensitive)) result << value;
	}
	const QString label = part->instanceTitle();
	if (!label.isEmpty()) result.prepend(label);
	return result.join(", ");
}

QList<ConnectorItem *> CircuitText::joinedPins(ConnectorItem * pin) const
{
	const QList<ConnectorItem *> items = BreadboardGridModel::joinedTo(pin);
	QList<ConnectorItem *> result;
	Q_FOREACH (ConnectorItem * item, items) {
		if (item->attachedTo() == nullptr || item->attachedToItemType() == ModelPart::Wire || item->attachedToItemType() == ModelPart::Breadboard) continue;
		if (!result.contains(item)) result.append(item);
	}
	return result;
}

bool CircuitText::isAlone(ConnectorItem * pin) const
{
	Q_FOREACH (ConnectorItem * other, joinedPins(pin)) {
		if (other == pin) continue;
		const bool sameInside = other->attachedTo() == pin->attachedTo() && !pin->busID().isEmpty() && pin->busID() == other->busID();
		if (!sameInside) return false;
	}
	return true;
}

QStringList CircuitText::problems() const
{
	QStringList result;
	Q_FOREACH (ItemBase * part, m_parts) {
		const QString name = BreadboardGridModel::partName(part);
		const QList<ConnectorItem *> pins = BreadboardGridModel::pinsInOrder(part);

		if (std::all_of(pins.begin(), pins.end(), [this](ConnectorItem * pin) { return isAlone(pin); })) {
			result << tr("%1 is not connected to anything.").arg(name);
		}

		QStringList loose;
		bool plugged = false;
		Q_FOREACH (ConnectorItem * pin, pins) {
			if (pin->connectorType() != Connector::Male) continue;
			if (holeOf(pin) != nullptr) plugged = true;
			else if (pin->connectedToItems().isEmpty()) loose << BreadboardGridModel::pinName(pin);
		}
		if (plugged && !loose.isEmpty()) result << tr("%1 is only partly in the breadboard. Not in a hole: %2.").arg(name, loose.join(", "));

		for (int i = 0; i < pins.count(); i++) {
			const QList<ConnectorItem *> joined = isPower(part) ? joinedPins(pins.at(i)) : QList<ConnectorItem *>();
			ConnectorItem * hole = holeOf(pins.at(i));
			for (int j = i + 1; j < pins.count(); j++) {
				const bool sameInside = !pins.at(i)->busID().isEmpty() && pins.at(i)->busID() == pins.at(j)->busID();
				if (sameInside) continue;
				const QString both = tr("%1 %2 and %3").arg(name, BreadboardGridModel::pinName(pins.at(i)), BreadboardGridModel::pinName(pins.at(j)));
				if (joined.contains(pins.at(j))) {
					result << tr("Short circuit: %1 are joined together. Do not connect the power.").arg(both);
					continue;
				}
				ConnectorItem * other = holeOf(pins.at(j));
				if (hole == nullptr || other == nullptr || hole->attachedTo() != other->attachedTo()) continue;
				if (hole == other || (!hole->busID().isEmpty() && hole->busID() == other->busID())) result << tr("%1 are in the same strip, which joins them together.").arg(both);
			}
		}
	}
	if (m_looseWires == 1) result << tr("One wire has a loose end.");
	else if (m_looseWires > 1) result << tr("%1 wires have a loose end.").arg(m_looseWires);
	return result;
}

QStringList CircuitText::unusedPins() const
{
	QStringList result;
	Q_FOREACH (ItemBase * part, m_parts) {
		const QList<ConnectorItem *> pins = BreadboardGridModel::pinsInOrder(part);
		QStringList unused;
		Q_FOREACH (ConnectorItem * pin, pins) {
			if (isAlone(pin)) unused << BreadboardGridModel::pinName(pin);
		}
		if (unused.isEmpty() || unused.count() == pins.count()) continue;		// the second is listed as a problem
		const QString name = BreadboardGridModel::partName(part);
		result << (unused.count() > MaxPinsListed ? tr("%1: %2 of its %3 pins").arg(name).arg(unused.count()).arg(pins.count())
												  : tr("%1: %2", "part label, list of pins").arg(name, unused.join(", ")));
	}
	return result;
}

QStringList CircuitText::connections() const
{
	QStringList result;
	QSet<ConnectorItem *> done;
	Q_FOREACH (ItemBase * part, m_parts) {
		Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
			if (done.contains(pin)) continue;
			const QList<ConnectorItem *> joined = joinedPins(pin);
			QStringList names;
			Q_FOREACH (ConnectorItem * other, joined) {
				done.insert(other);
				names << nameOf(other);
			}
			if (isAlone(pin)) continue;
			names.removeDuplicates();
			names.sort();
			result << names.join(", ");
		}
	}
	return result;
}

QString CircuitText::report(const QString & title) const
{
	QStringList lines { tr("Circuit report: %1").arg(title), QString() };

	const QStringList wrong = problems();
	lines << tr("Problems:");
	if (wrong.isEmpty()) lines << tr("None found. This checks how the pins are joined, not whether the circuit works.");
	Q_FOREACH (const QString & problem, wrong) lines << "- " + problem;

	lines << QString() << tr("Parts:");
	if (m_parts.isEmpty()) lines << tr("There are no parts.");
	Q_FOREACH (ItemBase * part, m_parts) {
		QString board;
		const QStringList places = pinPlaces(part, board);
		QString line = tr("%1: %2.").arg(titleOf(part), places.isEmpty() ? tr("beside the breadboard") : places.join(", "));
		if (!board.isEmpty()) line += " " + tr("On %1.").arg(board);
		lines << "- " + line;
	}

	lines << QString() << tr("Pins that are joined together:");
	const QStringList joined = connections();
	if (joined.isEmpty()) lines << tr("None.");
	for (int i = 0; i < joined.count(); i++) lines << tr("%1. %2", "number, list of pins").arg(i + 1).arg(joined.at(i));

	const QStringList unused = unusedPins();
	if (!unused.isEmpty()) {
		lines << QString() << tr("Pins connected to nothing:");
		Q_FOREACH (const QString & pins, unused) lines << "- " + pins;
	}

	lines << QString() << tr("Wires: %1").arg(m_cables.count());
	Q_FOREACH (const Cable & cable, m_cables) {
		QStringList ends;
		Q_FOREACH (ConnectorItem * end, cable.ends) ends << nameOf(end);
		lines << "- " + ends.join(tr(" to ", "one end of a wire to the other"));
	}
	return lines.join("\n") + "\n";
}

QString CircuitText::placeText(ItemBase * part) const
{
	const QString title = titleOf(part);
	QList<ConnectorItem *> placed;
	QStringList loose;
	Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
		if (holeOf(pin) != nullptr) placed << pin;
		else if (pin->connectorType() == Connector::Male && pin->connectedToItems().isEmpty()) loose << BreadboardGridModel::pinName(pin);
	}
	if (placed.isEmpty()) return tr("Put %1, beside the breadboard.").arg(title);

	QString result;
	const QString family = part->family().toLower();
	if (placed.count() == 2 && family == "resistor") {
		result = tr("Place %1, from %2 to %3. Either direction.").arg(title, nameOf(holeOf(placed.first())), nameOf(holeOf(placed.last())));
	}
	else if (placed.count() <= MaxPinsListed) {
		QString board;
		QStringList places = pinPlaces(part, board);
		bool isLed = false;
		Q_FOREACH (ConnectorItem * pin, placed) {
			const QString name = BreadboardGridModel::pinName(pin);
			isLed = isLed || (placed.count() == 2 && family.contains("led") && name.contains("anode", Qt::CaseInsensitive));
		}
		if (places.count() == 2) places = { tr("%1 and %2").arg(places.first(), places.last()) };
		result = tr("Place %1, with %2.").arg(title, places.join(", "));
		if (!board.isEmpty()) result = tr("On %1: %2").arg(board, result);
		if (isLed) result += " " + tr("The anode is plus, usually the longer leg.");
	}
	else {
		ConnectorItem * start = holeOf(placed.first());
		const BreadboardGridModel * board = boardOf(start);
		QMap<int, QPair<int, int>> rows;		// row, first and last column
		Q_FOREACH (ConnectorItem * pin, placed) {
			const QModelIndex at = board->indexOf(holeOf(pin));
			if (!at.isValid()) continue;
			auto range = rows.value(at.row(), qMakePair(at.column(), at.column()));
			rows.insert(at.row(), qMakePair(qMin(range.first, at.column()), qMax(range.second, at.column())));
		}
		QStringList spans;
		for (auto it = rows.constBegin(); it != rows.constEnd(); ++it) {
			spans << tr("%1 to %2").arg(board->layout().holeName(it.key(), it.value().first), board->layout().holeName(it.key(), it.value().second));
		}
		result = tr("Place %1, with %2 in %3. Its %4 pins are in %5.").arg(title, BreadboardGridModel::pinName(placed.first()), nameOf(start))
				 .arg(placed.count()).arg(spans.join(tr(" and ")));
	}
	if (!loose.isEmpty()) result += " " + tr("Not in a hole: %1.").arg(loose.join(", "));
	return result;
}

QList<CircuitText::PhasedStep> CircuitText::phasedSteps() const
{
	struct Placed { ItemBase * part; ConnectorItem * hole; int rank; };
	QList<Placed> placed;
	Q_FOREACH (ItemBase * part, m_parts) {
		Placed item { part, nullptr, buildRank(part) };
		Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
			if ((item.hole = holeOf(pin)) != nullptr) break;
		}
		if (item.hole == nullptr) item.rank = 100;		// beside the breadboard
		placed.append(item);
	}
	std::stable_sort(placed.begin(), placed.end(), [this](const Placed & a, const Placed & b) {
		if (a.rank != b.rank) return a.rank < b.rank;
		return a.hole != nullptr && b.hole != nullptr && orderOf(a.hole) < orderOf(b.hole);
	});

	QList<PhasedStep> result, power;
	for (const Placed & item : placed) {
		const Step step { placeText(item.part), item.hole };
		// a battery beside the breadboard does nothing until its wires go in
		if (isPower(item.part) && item.hole != nullptr) power.append({ Phase::Power, step });
		else result.append({ Phase::Parts, step });
	}
	for (const Cable & cable : m_cables) {
		for (int i = 1; i < cable.ends.count(); i++) {
			ConnectorItem * from = cable.ends.first(), * to = cable.ends.at(i);
			const QString text = cable.power ? tr("Connect %1 to %2.") : tr("Connect a wire from %1 to %2.");
			ConnectorItem * place = nullptr;
			Q_FOREACH (ConnectorItem * end, QList<ConnectorItem *>({ from, to })) {
				if (place == nullptr) place = (boardOf(end) != nullptr) ? end : holeOf(end);
			}
			const Step step { text.arg(buildNameOf(from), buildNameOf(to)), place };
			if (cable.power) power.append({ Phase::Power, step });
			else result.append({ Phase::Wires, step });
		}
	}
	return result + power;
}

QList<CircuitText::Step> CircuitText::steps() const
{
	QList<Step> result;
	for (const PhasedStep & item : phasedSteps()) result.append(item.step);
	return result;
}

QStringList CircuitText::boardDescriptions() const
{
	QStringList result;
	for (const auto & board : m_boards) {
		const BreadboardLayout & layout = board->layout();
		QStringList rows;
		bool halves = false;
		for (int r = 0; r < layout.rowCount(); r++) {
			const BreadboardLayout::Row & row = layout.row(r);
			if (row.rail) {
				QString name = layout.rowName(r);
				if (row.sign == BreadboardLayout::Sign::Plus) name = tr("%1 (red, plus)").arg(name);
				if (row.sign == BreadboardLayout::Sign::Minus) name = tr("%1 (black or blue, minus)").arg(name);
				rows << name;
				continue;
			}
			int last = r;
			while (last + 1 < layout.rowCount() && !layout.row(last + 1).rail && layout.row(last + 1).section == row.section) last++;
			if (row.section == BreadboardLayout::Section::LowerHalf) {
				rows << tr("center gap");
				halves = true;
			}
			rows << (last == r ? tr("row %1").arg(row.letter) : tr("rows %1 to %2").arg(row.letter, layout.row(last).letter));
			r = last;
		}
		result << tr("%1: %2 columns. From top to bottom: %3.").arg(titleOf(board->breadboard())).arg(layout.columnCount()).arg(rows.join(", "));
		if (halves) result << tr("The holes of one column are joined together, but not across the center gap.");
	}
	return result;
}

QStringList CircuitText::stripContents() const
{
	QStringList result;
	for (const auto & board : m_boards) {
		const BreadboardLayout & layout = board->layout();
		struct Strip { bool rail; int row; int lastRow; int column; int lastColumn; QStringList contents; };
		QHash<QString, int> index;
		QList<Strip> strips;
		QHash<int, QSet<QString>> railParts;
		for (int c = 0; c < layout.columnCount(); c++) {
			for (int r = 0; r < layout.rowCount(); r++) {
				ConnectorItem * hole = board->connectorAt(board->index(r, c));
				if (hole == nullptr) continue;
				const bool rail = layout.row(r).rail;
				const QString key = hole->busID().isEmpty() ? QString("%1 %2").arg(r).arg(c) : hole->busID();
				if (rail) railParts[r].insert(key);
				if (!index.contains(key)) {
					index.insert(key, strips.count());
					strips.append({ rail, r, r, c, c, QStringList() });
				}
				Strip & strip = strips[index.value(key)];
				strip.row = qMin(strip.row, r);
				strip.lastRow = qMax(strip.lastRow, r);
				strip.lastColumn = c;

				for (const QPointer<ConnectorItem> & other : hole->connectedToItems()) {
					if (other == nullptr || other->attachedTo() == nullptr) continue;
					if (other->attachedToItemType() != ModelPart::Wire) {
						strip.contents << tr("%1 in %2").arg(nameOf(other), layout.holeName(r, c));
						for (const QPointer<ConnectorItem> & onPin : other->connectedToItems()) {		// a wire joined to the pin itself
							if (onPin == nullptr || onPin->attachedToItemType() != ModelPart::Wire || !onPin->attachedTo()->isEverVisible() || onPin->attachedTo()->getRatsnest()) continue;
							Q_FOREACH (ConnectorItem * end, BreadboardGridModel::farEnds(onPin)) strip.contents << tr("a wire to %1").arg(nameOf(end));
						}
						continue;
					}
					if (other->attachedTo()->getRatsnest()) continue;
					QStringList ends;
					Q_FOREACH (ConnectorItem * end, BreadboardGridModel::farEnds(other)) ends << nameOf(end);
					strip.contents << (ends.isEmpty() ? tr("a wire with a loose end in %1").arg(layout.holeName(r, c))
													  : tr("a wire from %1 to %2").arg(layout.holeName(r, c), ends.join(tr(" and "))));
				}
			}
		}
		std::stable_sort(strips.begin(), strips.end(), [](const Strip & a, const Strip & b) {
			if (a.rail != b.rail) return a.rail;
			return a.rail && a.row < b.row;
		});
		for (const Strip & strip : strips) {
			if (strip.contents.isEmpty()) continue;
			QString name;
			if (strip.rail) {
				name = layout.rowName(strip.row);
				if (railParts.value(strip.row).count() > 1) name = tr("%1, columns %2 to %3").arg(name).arg(strip.column + 1).arg(strip.lastColumn + 1);
			}
			else if (strip.row == strip.lastRow) name = layout.holeName(strip.row, strip.column);
			else name = tr("Column %1, rows %2 to %3").arg(strip.column + 1).arg(layout.row(strip.row).letter, layout.row(strip.lastRow).letter);
			if (m_boards.size() > 1) name = tr("%1 of %2", "hole name, breadboard label").arg(name, BreadboardGridModel::partName(board->breadboard()));
			result << tr("%1: %2.").arg(name, strip.contents.join(", "));
		}
	}
	return result;
}

QString CircuitText::instructions(const QString & title, const QString & description) const
{
	QStringList lines { title, QString() };
	if (!description.trimmed().isEmpty()) lines << tr("Description: %1").arg(description.trimmed()) << QString();

	const QStringList wrong = problems();
	if (!wrong.isEmpty()) {
		lines << tr("Check these before you build:");
		Q_FOREACH (const QString & problem, wrong) lines << "- " + problem;
		lines << QString();
	}

	lines << boardDescriptions() << QString();

	lines << tr("Parts needed:");
	if (m_parts.isEmpty() && m_cables.isEmpty()) lines << tr("There are no parts.");
	Q_FOREACH (ItemBase * part, m_parts) lines << "- " + titleOf(part);
	int wires = 0;
	for (const Cable & cable : m_cables) {
		if (!cable.power) wires += cable.ends.count() - 1;
	}
	if (wires == 1) lines << "- " + tr("1 jumper wire");
	else if (wires > 1) lines << "- " + tr("%1 jumper wires").arg(wires);

	int number = 0;
	const QList<PhasedStep> all = phasedSteps();
	for (int i = 0; i < all.count(); i++) {
		if (i == 0 || all.at(i).phase != all.at(i - 1).phase) {
			lines << QString();
			switch (all.at(i).phase) {
			case Phase::Parts: lines << tr("Place the parts:"); break;
			case Phase::Wires: lines << tr("Add the wires:"); break;
			case Phase::Power: lines << tr("Connect the power last:"); break;
			}
		}
		lines << tr("%1. %2", "step number, step").arg(++number).arg(all.at(i).step.text);
	}

	const QStringList strips = stripContents();
	if (!strips.isEmpty()) {
		lines << QString() << tr("Check your work:");
		Q_FOREACH (const QString & strip, strips) lines << "- " + strip;
	}
	return lines.join("\n") + "\n";
}
