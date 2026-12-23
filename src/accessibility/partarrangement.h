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

#ifndef PARTARRANGEMENT_H
#define PARTARRANGEMENT_H

#include "boardarranger.h"

#include <QCoreApplication>
#include <QList>

class ItemBase;
class PCBSketchWidget;
class PcbText;
class QUndoStack;

/** Arranges the parts in the PCB view, and fits the board around them. */
class PartArrangement
{
	Q_DECLARE_TR_FUNCTIONS(PartArrangement)

public:
	PartArrangement(PCBSketchWidget * pcb, const PcbText & text);

	// why the parts cannot be arranged, if they cannot
	QString problem() const { return m_problem; }
	QSizeF boardSize() const { return m_oldSize; }		// in millimeters
	// the size to make the board; if it is not set, as small as possible
	void setBoardSize(const QSizeF & size) { m_wanted = size; }
	bool hasWantedSize() const { return m_wanted.isValid(); }
	// parts that can move, and which of them belong at an edge
	QList<ItemBase *> movableParts() const;
	void setAtEdge(const QList<ItemBase *> & parts);
	// about the smallest board the parts fit on
	QSizeF smallestSize() const;
	// looks for a layout with this many millimeters between parts
	bool find(double gap);
	// moves the parts, as one step that can be undone; this also removes traces
	void apply(QUndoStack * undoStack);
	// what changed, in words
	QString summary() const;

protected:
	void spread();
	QStringList edgeLines() const;
	void placeLabels(QUndoStack * undoStack);

	PCBSketchWidget * m_pcb;
	ItemBase * m_board = nullptr;
	QList<ItemBase *> m_items;		// in the order of the arranger's parts
	BoardArranger m_before;
	BoardArranger m_after;
	QPointF m_corner;
	QSizeF m_oldSize;
	QSizeF m_newSize;
	QString m_problem;
	QSizeF m_wanted;
	QList<BoardArranger::Side> m_sides;		// in the order of the arranger's parts
	int m_locked = 0;
};

#endif
