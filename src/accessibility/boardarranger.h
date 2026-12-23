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

#ifndef BOARDARRANGER_H
#define BOARDARRANGER_H

#include <QList>
#include <QPointF>
#include <QSizeF>

/**
 * Finds a compact place for each part on a rectangular circuit board, with
 * connected parts close together. It knows nothing about sketches, so it can
 * be tested on its own. All lengths are in millimeters, from the top left
 * corner of the board.
 */
class BoardArranger
{
public:
	struct Pin {
		QPointF pos;		// from the middle of the part, before turning
		int net = -1;		// pins with the same number are connected
	};
	struct Part {
		QSizeF size;
		QList<Pin> pins;
		QPointF center;		// where it is, and then where it goes
		int turns = 0;		// quarter turns clockwise, on top of how it is now
		bool fixed = false;
		bool turnable = true;
		bool atEdge = false;	// belongs at any edge of the board
	};

	QList<Part> parts;
	double gap = 2;			// between two parts, and between a part and the edge
	QSizeF largest;			// the board cannot be bigger than this, if it is set

	// tries several times and keeps the best; false if the parts do not fit
	bool arrange(unsigned int seed = 1);

	// the smallest board for the parts where they are now
	QSizeF boardSize() const;
	// the total length of the shortest straight lines that join every net
	double connectionLength() const;
	int crossings() const;
	bool hasOverlaps() const;

	// the side of the board that a part is at
	enum Side { NoSide, Left, Right, Top, Bottom };
	Side sideOf(int part) const;
	// after the board gets bigger, moves each part out to the side it was at
	void moveToSides(const QSizeF & board, const QList<Side> & sides);

	static QPointF turned(QPointF point, int turns);
};

#endif
