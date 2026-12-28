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

#include "circuitrows.h"

#include "breadboardgridmodel.h"
#include "circuittext.h"
#include "connectors/connectoritem.h"
#include "sketch/pcbsketchwidget.h"

int CircuitRows::netOf(ConnectorItem * pin) const
{
	for (int i = 0; i < m_nets.count(); i++) {
		for (const QList<ConnectorItem *> & piece : m_nets.at(i).pieces) {
			if (piece.contains(pin)) return i;
		}
	}
	return -1;
}

CircuitRow CircuitRows::pinRow(ConnectorItem * pin) const
{
	CircuitRow row;
	ItemBase * part = pin->attachedTo()->layerKinChief();
	row.owner = BreadboardGridModel::partName(part);
	row.key = QString("%1 %2").arg(part->id()).arg(pin->connectorSharedID());
	row.net = netOf(pin);
	const QString name = BreadboardGridModel::pinName(pin);
	if (row.net < 0) {
		row.text = tr("%1: not connected", "pin name").arg(name);
		return row;
	}
	QList<ConnectorItem *> others;
	for (const QList<ConnectorItem *> & piece : m_nets.at(row.net).pieces) others << piece;
	others.removeOne(pin);
	row.text = tr("%1: joined to %2", "pin name, list of pins").arg(name, namesOf(others));
	return row;
}

QList<CircuitRow> CircuitRows::pinRows(ItemBase * part) const
{
	QList<CircuitRow> rows;
	Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) rows << pinRow(pin);
	return rows;
}

CircuitRow CircuitRows::connectionsRow() const
{
	CircuitRow all;
	all.key = "connections";
	all.text = m_nets.isEmpty() ? tr("No connections") : tr("Connections, %1").arg(m_nets.count());
	const QList<QList<ConnectorItem *>> groups = nets();
	for (int i = 0; i < groups.count(); i++) {
		CircuitRow net;
		net.text = tr("%1 pins: %2", "number, list of pins").arg(groups.at(i).count()).arg(namesOf(groups.at(i)));
		Q_FOREACH (ConnectorItem * pin, groups.at(i)) {
			CircuitRow row;
			row.net = i;
			row.text = namesOf({pin});
			row.key = "in net " + pinRow(pin).key;
			net.rows << row;
		}
		net.key = net.rows.first().key + " net";
		all.rows << net;
	}
	return all;
}

QList<CircuitRow> CircuitRows::schematic() const
{
	if (m_parts.isEmpty()) return { { tr("There are no parts in the schematic"), "empty", QString(), -1, {} } };

	QList<CircuitRow> rows;
	Q_FOREACH (ItemBase * part, m_parts) {
		CircuitRow row;
		row.key = QString::number(part->id());
		row.rows = pinRows(part);
		row.text = row.rows.count() == 1 ? tr("%1, 1 pin").arg(CircuitText::titleOf(part))
										 : tr("%1, %2 pins").arg(CircuitText::titleOf(part)).arg(row.rows.count());
		rows << row;
	}
	rows << connectionsRow();
	if (m_needed > 0) rows << CircuitRow { tr("%1 of %2 connections are drawn as lines").arg(m_finished).arg(m_needed), "drawn", QString(), -1, {} };
	return rows;
}
