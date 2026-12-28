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

#ifndef INSIDEDIALOG_H
#define INSIDEDIALOG_H

#include "announce.h"

#include <QDialog>
#include <QPointer>
#include <memory>

/**
 * A dialog shown inside its window instead of in a window of its own. When a
 * separate dialog closes, screen readers read the title of the window behind
 * it before the control that has the focus. Here, that window is never left.
 *
 * Until it closes, the rest of the window gets no keys or clicks. Then the
 * focus goes back to where it was. The screen reader is told when the dialog
 * is destroyed, so what the caller does first, such as going to another hole,
 * is part of the same move.
 */
class InsideDialog : public QDialog
{
	Q_OBJECT

public:
	explicit InsideDialog(const QString & title, QWidget * parent);

	void setVisible(bool visible) override;
	void done(int result) override;

protected:
	bool focusNextPrevChild(bool next) override;
	void keyPressEvent(QKeyEvent * event) override;
	void paintEvent(QPaintEvent * event) override;
	bool eventFilter(QObject * object, QEvent * event) override;

private:
	bool isOurs(QObject * object) const;
	void place();

	QPointer<QWidget> m_returnTo;
	std::unique_ptr<Accessibility::QuietFocusMove> m_quiet;
};

#endif
