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

#ifndef PCBTEXT_H
#define PCBTEXT_H

#include <QCoreApplication>
#include <QList>
#include <QRectF>
#include <QStringList>

class ConnectorItem;
class ItemBase;
class PCBSketchWidget;
class SketchWidget;

/**
 * Describes the circuit board in the PCB view as plain text, and finds what
 * would make it a bad board. Everything is read from the sketch when the
 * object is made, so make a new one each time.
 */
class PcbText
{
	Q_DECLARE_TR_FUNCTIONS(PcbText)

public:
	PcbText(PCBSketchWidget * pcb, SketchWidget * breadboard);

	QString report(const QString & title) const;
	// what must be put right before the board is made
	QStringList problems() const;
	QStringList problemsBeforeRouting() const;
	QStringList problemsBeforeArranging() const;		// arranging can put parts on the board
	// the design check calls a trace "Wire1350"; this says what it joins
	QStringList withTraceNames(const QStringList & messages) const;
	const QList<ItemBase *> & parts() const { return m_parts; }
	QList<QList<ConnectorItem *>> nets() const;
	static QRectF partRect(ItemBase * part);

protected:
	// pins that should be joined, in groups that copper already joins
	struct Net { QList<QList<ConnectorItem *>> pieces; int needed = 0; };

	void collectParts(SketchWidget * breadboard);
	void collectNets();
	QStringList partProblems() const;
	QStringList unfinishedConnections() const;
	QStringList overlaps() const;
	QStringList partsList() const;
	QString routedText() const;
	QString boardText() const;
	int holeCount() const;

	QStringList missingShapes() const;
	bool isOnBoard(ItemBase * part) const;
	static QString titleOf(ItemBase * part);
	static QString namesOf(const QList<ConnectorItem *> & pins);

	PCBSketchWidget * m_pcb;
	QList<ItemBase *> m_boards;
	QList<ItemBase *> m_parts;
	QList<ItemBase *> m_withoutShape;		// on the breadboard, but nothing to put on a board
	QList<ItemBase *> m_testers;		// such as a multimeter
	QList<Net> m_nets;
	QRectF m_board;
	int m_needed = 0;
	int m_finished = 0;
};

#endif
