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

#include "announce.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

bool Accessibility::screenReaderRunning()
{
#ifdef Q_OS_WIN
	// QAccessible::isActive() is no use here: it is also true when other
	// programs, such as password managers, look at the window.
	BOOL running = FALSE;
	return SystemParametersInfoW(SPI_GETSCREENREADER, 0, &running, 0) && running;
#else
	return false;
#endif
}
