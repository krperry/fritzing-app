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

#ifndef QUIETACCESSIBLE_H
#define QUIETACCESSIBLE_H

#include <QString>

class QDockWidget;
class QLabel;
class QListWidget;
class QTabBar;

/**
 * What a screen reader is told about the breadboard grid. As a table, every
 * arrival also read the panel, the table, the column heading, and a row and
 * column number that do not match the board. A hole already says its own name,
 * so the grid is given as a plain pane of holes instead.
 */
namespace QuietAccessible {

void install();
/** The bar itself has the name of the current tab, so that was read twice. */
void makeQuiet(QTabBar * bar);
/**
 * JAWS reads the name of a list when the focus comes to it, and again with the
 * first item. So the list has no name, and the first item that is read says it.
 */
void makeQuiet(QListWidget * list);
/**
 * Lets the keyboard reach and press a label that is a link, and gives it to
 * screen readers as a button. The text of the label is its name, if none is given.
 */
void makeButton(QLabel * link, const QString & name = QString());
/** Do not read the name of this dock around the control that has the focus. */
void makeQuiet(QDockWidget * dock);

}

#endif
