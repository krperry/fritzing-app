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

#include "breadboardgridmodel.h"
#include "circuittext.h"

#include "items/wire.h"
#include "model/modelpart.h"
#include "viewgeometry.h"

#include <QSet>

#include <algorithm>

static constexpr int MaxShortStripItems = 3;

BreadboardGridModel::BreadboardGridModel(QObject * parent) : QAbstractTableModel(parent)
{
}

void BreadboardGridModel::setBreadboard(ItemBase * breadboard)
{
	beginResetModel();
	m_breadboard = breadboard;
	m_holes.clear();
	m_buses.clear();
	m_prefix.clear();
	m_prefixIndex = QPersistentModelIndex();

	QList<BreadboardLayout::Hole> holes;
	if (breadboard != nullptr) {
		Q_FOREACH (ConnectorItem * connector, breadboard->cachedConnectorItems()) {
			if (connector->connectorType() != Connector::Female) continue;

			BreadboardLayout::Hole hole;
			hole.name = connector->connectorSharedName();
			// use the breadboard's own coordinates, so that rotating it changes nothing
			hole.pos = breadboard->mapFromItem(connector, connector->rect().center());
			hole.bus = connector->busID();
			if (!hole.bus.isEmpty()) m_buses[hole.bus].append(m_holes.count());
			holes.append(hole);
			m_holes.append(connector);
		}
	}
	m_layout.build(holes);

	// the boards that are drawn with red and blue lines beside the rails
	static const QStringList markedBoards {
		"Breadboard-RSR03MB102-ModuleID",
		"0152b316-ca6e-11ee-a6fa-8be78db221f8BreadboardModuleID",
		"13f88e58b86d08d73d112f0fb05e6968"
	};
	if (breadboard != nullptr && markedBoards.contains(breadboard->moduleID())) m_layout.markRails();
	endResetModel();
}

bool BreadboardGridModel::isStale() const
{
	if (m_breadboard == nullptr) return true;
	for (const QPointer<ConnectorItem> & hole : m_holes) {
		if (hole == nullptr) return true;
	}
	return false;
}

void BreadboardGridModel::contentsChanged()
{
	if (rowCount() == 0) return;
	Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
}

int BreadboardGridModel::rowCount(const QModelIndex & parent) const
{
	return parent.isValid() ? 0 : m_layout.rowCount();
}

int BreadboardGridModel::columnCount(const QModelIndex & parent) const
{
	return parent.isValid() ? 0 : m_layout.columnCount();
}

QVariant BreadboardGridModel::data(const QModelIndex & index, int role) const
{
	if (!index.isValid()) return QVariant();

	switch (role) {
	case Qt::AccessibleTextRole:
		if (!m_reading.isEmpty()) return m_reading;
		if (m_knownHole == index && !m_describer) return nameAndContents(index);
		return m_arrival.isEmpty() ? shortDescription(index) : m_arrival + ". " + shortDescription(index);
	case Qt::ToolTipRole:
		return shortDescription(index).toHtmlEscaped();
	case Qt::DisplayRole: {
		if (connectorAt(index) == nullptr) return QString();
		if (!isUsed(index)) return QString(".");
		const QList<ItemBase *> parts = partsAt(index);
		return parts.isEmpty() ? tr("wire") : parts.first()->instanceTitle();
	}
	case Qt::TextAlignmentRole:
		return int(Qt::AlignCenter);
	default:
		return QVariant();
	}
}

QVariant BreadboardGridModel::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (role != Qt::DisplayRole) return QVariant();
	if (orientation == Qt::Horizontal) return QString::number(section + 1);
	return (section < m_layout.rowCount()) ? m_layout.rowName(section) : QVariant();
}

ConnectorItem * BreadboardGridModel::connectorAt(const QModelIndex & index) const
{
	if (!index.isValid()) return nullptr;
	const int hole = m_layout.holeAt(index.row(), index.column());
	return (hole < 0) ? nullptr : m_holes.at(hole).data();
}

QModelIndex BreadboardGridModel::indexOf(ConnectorItem * hole) const
{
	if (hole == nullptr) return QModelIndex();
	for (int r = 0; r < m_layout.rowCount(); r++) {
		for (int c = 0; c < m_layout.columnCount(); c++) {
			const int i = m_layout.holeAt(r, c);
			if (i >= 0 && m_holes.at(i) == hole) return index(r, c);
		}
	}
	return QModelIndex();
}

QModelIndex BreadboardGridModel::firstHole() const
{
	for (int r = 0; r < m_layout.rowCount(); r++) {
		for (int c = 0; c < m_layout.columnCount(); c++) {
			if (m_layout.holeAt(r, c) >= 0) return index(r, c);
		}
	}
	return QModelIndex();
}

void BreadboardGridModel::setSpokenPrefix(const QModelIndex & index, const QString & prefix)
{
	m_prefixIndex = index;
	m_prefix = prefix;
}

QString BreadboardGridModel::partName(ItemBase * part)
{
	if (part == nullptr) return QString();
	const QString label = part->instanceTitle();
	return label.isEmpty() ? part->title() : label;
}

QString BreadboardGridModel::pinName(ConnectorItem * pin)
{
	const QString name = pin->connectorSharedName().trimmed();
	if (name.isEmpty()) return tr("unnamed pin");
	bool isNumber = false;
	name.toInt(&isNumber);
	return isNumber ? tr("pin %1").arg(name) : name;
}

QString BreadboardGridModel::connectorName(ConnectorItem * connector) const
{
	const QModelIndex hole = indexOf(connector);
	if (hole.isValid()) return m_layout.holeName(hole.row(), hole.column());
	return tr("%1 %2", "part label, pin name").arg(partName(connector->attachedTo()), pinName(connector));
}

QList<ConnectorItem *> BreadboardGridModel::joinedTo(ConnectorItem * connector)
{
	QList<ConnectorItem *> result { connector };
	QSet<ConnectorItem *> found { connector };
	auto add = [&](ConnectorItem * other) {
		if (other == nullptr || other->attachedTo() == nullptr || found.contains(other)) return;
		ItemBase * item = other->attachedTo();
		if (!item->isEverVisible() || item->getRatsnest() || item->itemType() == ModelPart::Symbol) return;
		found.insert(other);
		result.append(other);
	};
	for (int i = 0; i < result.count(); i++) {
		ConnectorItem * item = result.at(i);
		for (const QPointer<ConnectorItem> & other : item->connectedToItems()) add(other);
		QList<ConnectorItem *> inside;
		item->attachedTo()->busConnectorItems(item, inside);
		Q_FOREACH (ConnectorItem * other, inside) add(other);
	}
	return result;
}

QList<ConnectorItem *> BreadboardGridModel::farEnds(ConnectorItem * wireEnd)
{
	// a wire with bends is several wires joined end to end
	QList<ConnectorItem *> result;
	QSet<ConnectorItem *> visited;
	QList<ConnectorItem *> pending { wireEnd };
	while (!pending.isEmpty()) {
		ConnectorItem * end = pending.takeFirst();
		if (visited.contains(end)) continue;
		visited.insert(end);

		auto * wire = qobject_cast<Wire *>(end->attachedTo());
		if (wire == nullptr) continue;
		ConnectorItem * other = wire->otherConnector(end);
		if (other == nullptr || visited.contains(other)) continue;
		visited.insert(other);

		for (const QPointer<ConnectorItem> & next : other->connectedToItems()) {
			if (next == nullptr) continue;
			if (next->attachedToItemType() == ModelPart::Wire) pending.append(next);
			else if (!result.contains(next)) result.append(next);
		}
	}
	return result;
}

QStringList BreadboardGridModel::attachments(ConnectorItem * connector) const
{
	QStringList result;
	if (connector == nullptr) return result;

	for (const QPointer<ConnectorItem> & other : connector->connectedToItems()) {
		if (other == nullptr || other->attachedTo() == nullptr) continue;
		if (other->attachedToItemType() != ModelPart::Wire) {
			result.append(connectorName(other));
			continue;
		}
		if (other->attachedTo()->getRatsnest()) continue;

		QStringList ends;
		Q_FOREACH (ConnectorItem * end, farEnds(other)) {
			if (end != connector) ends.append(connectorName(end));
		}
		result.append(ends.isEmpty() ? tr("wire with a loose end") : tr("wire to %1").arg(ends.join(tr(" and "))));
	}
	result.removeDuplicates();
	return result;
}

QList<ConnectorItem *> BreadboardGridModel::strip(ConnectorItem * hole) const
{
	QList<ConnectorItem *> result;
	if (hole == nullptr) return result;
	for (int i : m_buses.value(hole->busID())) {
		if (m_holes.at(i) != nullptr) result.append(m_holes.at(i));
	}
	return result;
}

QString BreadboardGridModel::nameAndContents(const QModelIndex & index) const
{
	const QString name = m_layout.holeName(index.row(), index.column());
	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) return tr("%1, no hole").arg(name);
	const QStringList here = attachments(hole);
	return name + ", " + (here.isEmpty() ? tr("empty") : here.join(", "));
}

QString BreadboardGridModel::shortDescription(const QModelIndex & index) const
{
	if (!index.isValid()) return QString();

	QString result;
	if (m_prefixIndex == index && !m_prefix.isEmpty()) result = m_prefix + ". ";
	if (m_describer) return result + m_describer(index);
	result += nameAndContents(index);

	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) return result;
	if (m_holeSpeech == SpeechSettings::HoleOnly) return result;
	const bool everything = m_holeSpeech == SpeechSettings::Everything;
	if (everything) Q_FOREACH (ItemBase * part, partsAt(index)) result += ", " + part->title();

	QStringList others;
	Q_FOREACH (ConnectorItem * other, strip(hole)) {
		if (other != hole) others.append(attachments(other));
	}
	others.removeDuplicates();
	if (others.isEmpty()) return result;

	const int extra = everything ? 0 : others.count() - MaxShortStripItems;
	QString list = others.mid(0, everything ? -1 : MaxShortStripItems).join(", ");
	if (extra > 0) list = tr("%1, and %2 more").arg(list).arg(extra);
	const bool rail = m_layout.row(index.row()).rail;
	return (rail ? tr("%1. Rail also has %2") : tr("%1. Strip also has %2")).arg(result, list);
}

QString BreadboardGridModel::details(const QModelIndex & index) const
{
	if (!index.isValid()) return QString();
	const QString name = m_layout.holeName(index.row(), index.column());
	QStringList lines;
	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) {
		return tr("%1. There is no hole here.").arg(name);
	}

	const QStringList here = attachments(hole);
	lines << tr("%1, %2.").arg(name, m_layout.sectionName(index.row()));
	const BreadboardLayout::Sign sign = m_layout.row(index.row()).sign;
	if (sign == BreadboardLayout::Sign::Plus) lines << tr("This is the red rail, normally used for plus.");
	if (sign == BreadboardLayout::Sign::Minus) lines << tr("This is the black rail, normally used for minus. Its line is blue in the picture.");
	lines << (here.isEmpty() ? tr("This hole is empty.") : tr("In this hole: %1.").arg(here.join(", ")));

	Q_FOREACH (ItemBase * part, partsAt(index)) {
		lines << tr("%1.").arg(CircuitText::titleOf(part));
	}

	const QList<ConnectorItem *> joined = strip(hole);
	if (joined.count() < 2) {
		lines << tr("This hole is not joined to any other hole.");
	}
	else if (m_layout.row(index.row()).rail) {
		lines << tr("Joined to every hole marked %1 in the same rail, %2 holes.").arg(m_layout.rowName(index.row())).arg(joined.count());
	}
	else {
		QStringList names;
		Q_FOREACH (ConnectorItem * other, joined) names.append(connectorName(other));
		names.sort();
		lines << tr("These holes are joined: %1.").arg(names.join(", "));
	}

	int used = 0;
	Q_FOREACH (ConnectorItem * other, joined) {
		if (other == hole) continue;
		const QStringList there = attachments(other);
		if (there.isEmpty()) continue;
		used++;
		lines << tr("%1 has %2.").arg(connectorName(other), there.join(", "));
	}
	if (used == 0 && joined.count() > 1) lines << tr("The other joined holes are empty.");
	return lines.join("\n");
}

QString BreadboardGridModel::connections(const QModelIndex & index) const
{
	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) return details(index);

	const QList<ConnectorItem *> items = joinedTo(hole);

	QStringList pins;
	Q_FOREACH (ConnectorItem * item, items) {
		if (item->attachedTo() == nullptr) continue;
		const int type = item->attachedToItemType();
		if (type == ModelPart::Wire || type == ModelPart::Breadboard) continue;
		pins.append(connectorName(item));
	}
	pins.removeDuplicates();
	pins.sort();

	const QString name = m_layout.holeName(index.row(), index.column());
	if (pins.isEmpty()) return tr("%1 is not connected to any part.").arg(name);
	return tr("%1 is connected to: %2.").arg(name, pins.join(", "));
}

ConnectorItem * BreadboardGridModel::holeAt(const QPointF & scenePos) const
{
	for (const QPointer<ConnectorItem> & hole : m_holes) {
		if (hole != nullptr && hole->mapRectToScene(hole->rect()).contains(scenePos)) return hole;
	}
	return nullptr;
}

QStringList BreadboardGridModel::occupants(ConnectorItem * hole, ItemBase * except) const
{
	QStringList result;
	if (hole == nullptr) return result;
	for (const QPointer<ConnectorItem> & other : hole->connectedToItems()) {
		if (other == nullptr || other->attachedTo() == nullptr || other->attachedTo()->getRatsnest()) continue;
		ItemBase * item = other->attachedTo()->layerKinChief();
		if (item == except) continue;
		result.append(other->attachedToItemType() == ModelPart::Wire ? tr("a wire") : partName(item));
	}
	result.removeDuplicates();
	return result;
}

QList<ConnectorItem *> BreadboardGridModel::pinsInOrder(ItemBase * part)
{
	QList<ConnectorItem *> pins = part->cachedConnectorItems();
	std::stable_sort(pins.begin(), pins.end(), [](ConnectorItem * a, ConnectorItem * b) {
		// connector2 comes before connector10
		const QString & first = a->connectorSharedID();
		const QString & second = b->connectorSharedID();
		return first.length() != second.length() ? first.length() < second.length() : first < second;
	});
	return pins;
}

QString BreadboardGridModel::wireName(ItemBase * item) const
{
	auto * wire = qobject_cast<Wire *>(item);
	if (wire == nullptr) return QString();
	auto name = [this](const QList<ConnectorItem *> & ends) {
		return ends.isEmpty() ? tr("a loose end") : connectorName(ends.first());
	};
	return tr("the wire from %1 to %2").arg(name(farEnds(wire->connector1())), name(farEnds(wire->connector0())));
}

ConnectorItem * BreadboardGridModel::freeHoleNear(ConnectorItem * hole) const
{
	ConnectorItem * best = nullptr;
	double bestDistance = 0;
	Q_FOREACH (ConnectorItem * other, strip(hole)) {
		if (other == hole || !occupants(other, nullptr).isEmpty()) continue;
		const double distance = QLineF(hole->sceneAdjustedTerminalPoint(nullptr), other->sceneAdjustedTerminalPoint(nullptr)).length();
		if (best != nullptr && distance >= bestDistance) continue;
		best = other;
		bestDistance = distance;
	}
	return best;
}

QList<ItemBase *> BreadboardGridModel::wiresAt(ConnectorItem * connector)
{
	QList<ItemBase *> result;
	if (connector == nullptr) return result;
	for (const QPointer<ConnectorItem> & other : connector->connectedToItems()) {
		if (other == nullptr || other->attachedTo() == nullptr || other->attachedToItemType() != ModelPart::Wire) continue;
		if (!other->attachedTo()->getRatsnest()) result.append(other->attachedTo());
	}
	return result;
}

bool BreadboardGridModel::isUsed(const QModelIndex & index) const
{
	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) return false;
	for (const QPointer<ConnectorItem> & other : hole->connectedToItems()) {
		if (other != nullptr && other->attachedTo() != nullptr && !other->attachedTo()->getRatsnest()) return true;
	}
	return false;
}

QList<ItemBase *> BreadboardGridModel::partsAt(const QModelIndex & index) const
{
	QList<ItemBase *> result;
	ConnectorItem * hole = connectorAt(index);
	if (hole == nullptr) return result;
	for (const QPointer<ConnectorItem> & other : hole->connectedToItems()) {
		if (other == nullptr || other->attachedTo() == nullptr) continue;
		if (other->attachedToItemType() == ModelPart::Wire) continue;
		ItemBase * part = other->attachedTo()->layerKinChief();
		if (!result.contains(part)) result.append(part);
	}
	return result;
}
