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

#ifndef CIRCUITTEXTDIALOG_H
#define CIRCUITTEXTDIALOG_H

#include <QDialog>

#include <functional>

class QLineEdit;
class QPlainTextEdit;

/** Shows plain text that can be read line by line and saved to a file. */
class CircuitTextDialog : public QDialog
{
	Q_OBJECT

public:
	// makeText is given the description, if the dialog asks for one
	CircuitTextDialog(const QString & title, const QString & fileName, const std::function<QString(const QString &)> & makeText,
					  bool hasDescription, QWidget * parent = nullptr);

	QString savedFile() const { return m_savedFile; }

protected:
	void save();

	QString m_fileName;
	QString m_savedFile;
	QLineEdit * m_description = nullptr;
	QPlainTextEdit * m_text = nullptr;
};

#endif
