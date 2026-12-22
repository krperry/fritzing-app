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

#ifndef FOCUSOUTLINE_H
#define FOCUSOUTLINE_H

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWidget>

/**
 * Draws a strong outline around whatever has the keyboard focus. It appears
 * when the keyboard is used to move around, and goes away at the next mouse
 * click, so people who use a mouse never see it. It also names controls that
 * would otherwise be read without a name.
 */
class FocusOutline : public QObject
{
	Q_OBJECT

public:
	// does nothing after the first call
	static void install();

protected:
	explicit FocusOutline(QObject * parent);

	bool eventFilter(QObject * object, QEvent * event) override;
	void setActive(bool active);
	void updateFrame();

	static bool movesFocus(const class QKeyEvent * event);
	static QRect focusRect(QWidget * widget);

	bool m_active = false;
	QPointer<QWidget> m_frame;
	QTimer m_timer;
};

#endif
