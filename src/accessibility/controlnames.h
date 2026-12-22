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

#ifndef CONTROLNAMES_H
#define CONTROLNAMES_H

#include <QString>

class QWidget;

namespace Accessibility {

/** Names a control, and the text field inside it if it has one. */
void setControlName(QWidget * control, const QString & name);

/**
 * Gives a control without a name one for screen readers: the tooltip of a
 * button, or the label beside or above a field. Does nothing if it has a name.
 */
void ensureControlName(QWidget * control);

}

#endif
