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
#include <QDialog>
#include <QList>
#include <QPair>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <functional>

namespace Accessibility {

/** True if a screen reader has told the system it is running. Windows only. */
bool screenReaderRunning();
/** For tests: act as if a screen reader is running, whether it is or not. */
void pretendScreenReader(bool running);

/** Calls undo when the focus leaves the widget. A later call replaces it. */
void untilFocusLeaves(QWidget * widget, const std::function<void()> & undo);
/** Gives the widget another name to be read, until the focus leaves it. */
void readAs(QWidget * widget, const QString & name);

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

/**
 * Keeps NVDA from reading all the text in a dialog when it opens: the labels
 * of all the fields, or a whole report. The control with the focus says enough.
 */
void readOnlyFocus(QDialog * dialog);

/**
 * Screen readers skip a focus change to the item they were on already. This
 * gives the widget and its items to them as new ones, so that they are read.
 */
void makeNew(QWidget * widget);

/**
 * While one of these exists, the screen reader is not told about focus and
 * selection changes. At the end it is told once, about the control that has
 * the focus then. Use it around code that moves the focus in several steps,
 * so that only the place it lands on is read. Messages wait until after that.
 * One inside another does nothing: the outer one tells everything at its end.
 */
class QuietFocusMove
{
public:
	QuietFocusMove();
	~QuietFocusMove();
	QuietFocusMove(const QuietFocusMove &) = delete;
	/** Tell the screen reader nothing at the end either. */
	void cancel() { m_cancelled = true; }
	QuietFocusMove & operator=(const QuietFocusMove &) = delete;

private:
	static void filter(QAccessibleEvent * event);

	static QAccessible::UpdateHandler s_previous;
	static int s_depth;
	bool m_cancelled = false;
	static QList<QPair<QPointer<QWidget>, QString>> s_messages;
};

}

#endif
