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

#ifndef HELDPART_H
#define HELDPART_H

#include <QList>
#include <QPointF>
#include <QPolygonF>
#include <QString>

/** One pin of a part, as measured before the part is placed or moved. */
struct HeldPin {
	QString id;
	QString name;
	QString bus;			// pins on the same bus are joined inside the part
	QPointF pos;			// in the scene
	bool plugs = false;		// goes into a hole
	bool bends = false;		// has a leg that can be bent to another hole
};

/** The shape of a part. Pin positions only matter relative to each other. */
struct HeldPart {
	QString title;
	QList<HeldPin> pins;
	QPolygonF body;
	bool isBreadboard = false;
};

#endif
