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

#ifndef BREADBOARDGRIDMODEL_H
#define BREADBOARDGRIDMODEL_H

#include <QAbstractTableModel>
#include <QHash>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QStringList>

#include <functional>

#include "breadboardlayout.h"
#include "speechsettings.h"
#include "connectors/connectoritem.h"
#include "items/itembase.h"

/**
 * Presents one breadboard as a table of holes. It keeps no copy of the
 * circuit: every description is read from the sketch when it is asked for.
 */
class BreadboardGridModel : public QAbstractTableModel
{
	Q_OBJECT

public:
	explicit BreadboardGridModel(QObject * parent = nullptr);

	void setBreadboard(ItemBase * breadboard);
	ItemBase * breadboard() const { return m_breadboard; }
	bool isStale() const;
	void contentsChanged();

	const BreadboardLayout & layout() const { return m_layout; }

	int rowCount(const QModelIndex & parent = QModelIndex()) const override;
	int columnCount(const QModelIndex & parent = QModelIndex()) const override;
	QVariant data(const QModelIndex & index, int role = Qt::DisplayRole) const override;
	QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

	ConnectorItem * connectorAt(const QModelIndex & index) const;
	QModelIndex indexOf(ConnectorItem * hole) const;
	QModelIndex firstHole() const;

	// extra words spoken before the hole the next time it is read
	void setSpokenPrefix(const QModelIndex & index, const QString & prefix);
	// where the user has just arrived, such as the name of the tab; only for
	// the screen reader's own reading of the cell, not for messages
	void setArrival(const QString & arrival) { m_arrival = arrival; }

	// all that the screen reader reads for the current hole, if not empty
	void setReading(const QString & reading) { m_reading = reading; }
	// a hole that the screen reader has read before: only its name and
	// what is in it are read again, until this is changed
	void setKnownHole(const QModelIndex & index) { m_knownHole = index; }

	QString shortDescription(const QModelIndex & index) const;
	QString details(const QModelIndex & index) const;
	QString connections(const QModelIndex & index) const;

	// while a part is held, the holes are described by where it would go
	void setHoleSpeech(SpeechSettings::HoleSpeech speech) { m_holeSpeech = speech; }
	void setDescriber(const std::function<QString(const QModelIndex &)> & describer) { m_describer = describer; }

	ConnectorItem * holeAt(const QPointF & scenePos) const;
	// what is in a hole, leaving out one part
	QStringList occupants(ConnectorItem * hole, ItemBase * except) const;
	// in the order of the part file; cachedConnectorItems has no fixed order
	static QList<ConnectorItem *> pinsInOrder(ItemBase * part);
	QList<ItemBase *> wiresAt(const QModelIndex & index) const { return wiresAt(connectorAt(index)); }
	static QList<ItemBase *> wiresAt(ConnectorItem * connector);
	QString wireName(ItemBase * wire) const;
	// the closest empty hole that is joined to this one by the breadboard
	ConnectorItem * freeHoleNear(ConnectorItem * hole) const;

	bool isUsed(const QModelIndex & index) const;
	QList<ItemBase *> partsAt(const QModelIndex & index) const;

	// Everything joined to this on the real board. Unlike collectEqualPotential,
	// it does not go through symbols that are only in the schematic.
	static QList<ConnectorItem *> joinedTo(ConnectorItem * connector);
	// what the other end of a wire is plugged into
	static QList<ConnectorItem *> farEnds(ConnectorItem * wireEnd);
	static QString partName(ItemBase * part);
	static QString pinName(ConnectorItem * pin);
	QString connectorName(ConnectorItem * connector) const;
	// what is plugged or wired straight into this connector
	QStringList attachments(ConnectorItem * connector) const;

protected:
	QString nameAndContents(const QModelIndex & index) const;
	QList<ConnectorItem *> strip(ConnectorItem * hole) const;

	QPointer<ItemBase> m_breadboard;
	BreadboardLayout m_layout;
	QList<QPointer<ConnectorItem>> m_holes;
	QHash<QString, QList<int>> m_buses;
	QPersistentModelIndex m_prefixIndex;
	QString m_prefix;
	QString m_arrival;
	QString m_reading;
	QPersistentModelIndex m_knownHole;
	std::function<QString(const QModelIndex &)> m_describer;
	SpeechSettings::HoleSpeech m_holeSpeech = SpeechSettings::HoleAndStrip;
};

#endif
