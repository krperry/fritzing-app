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

#ifndef BOARDFILES_H
#define BOARDFILES_H

#include <QByteArray>
#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QPointF>
#include <QSizeF>
#include <QStringList>

class ItemBase;
class PCBSketchWidget;

/**
 * Makes the one zip file that a board maker needs, and checks it by reading
 * it back. This takes the place of looking at a picture of the board.
 */
class BoardFiles
{
	Q_DECLARE_TR_FUNCTIONS(BoardFiles)

public:
	// what the files must have in them; everything is in inches from the
	// lower left corner of the board
	struct Expected {
		bool twoLayers = true;
		QSizeF size;
		QList<QPointF> holes;		// one for each pin that goes through the board
	};

	// Nothing is saved if this returns problems.
	static QStringList save(PCBSketchWidget * pcb, ItemBase * board, const QList<ItemBase *> & parts, const QString & zipPath, QString & summary);

	// files are named by the ends of their names, such as "_drill.txt"
	static QStringList check(const QHash<QString, QByteArray> & files, const Expected & expected, QString & summary);
};

#endif
