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

#ifndef ANNOUNCE_H
#define ANNOUNCE_H

#include <QAccessible>
#include <QString>
#include <QWidget>

namespace Accessibility {

/** True if a screen reader has told the system it is running. Windows only. */
bool screenReaderRunning();

/**
 * Ask a running screen reader to speak a message. Needs Qt 6.8; on older
 * versions callers must also show the message somewhere that can be read.
 */
inline void announce(QWidget * source, const QString & message)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
	if (source == nullptr || message.isEmpty() || !QAccessible::isActive()) return;
	QAccessibleAnnouncementEvent event(source, message);
	QAccessible::updateAccessibility(&event);
#else
	Q_UNUSED(source);
	Q_UNUSED(message);
#endif
}

}

#endif
