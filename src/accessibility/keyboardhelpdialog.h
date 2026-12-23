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

#ifndef KEYBOARDHELPDIALOG_H
#define KEYBOARDHELPDIALOG_H

#include <QDialog>

class QListWidget;
class QPlainTextEdit;

/**
 * Shows a Markdown file as plain text, one heading at a time. It is not
 * modal, so that a tutorial can be followed, and it keeps its place.
 */
class KeyboardHelpDialog : public QDialog
{
	Q_OBJECT

public:
	KeyboardHelpDialog(const QString & title, const QString & path, QWidget * parent);
	/** Show it where it was left. */
	void present();

	struct Topic { QString title; QString text; };
	static QList<Topic> readTopics(const QString & markdown);

protected:
	void showTopic(int row);
	bool eventFilter(QObject * object, QEvent * event) override;

	QList<Topic> m_topics;
	QListWidget * m_list = nullptr;
	QPlainTextEdit * m_text = nullptr;
};

#endif
