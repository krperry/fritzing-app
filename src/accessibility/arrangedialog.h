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

#ifndef ARRANGEDIALOG_H
#define ARRANGEDIALOG_H

#include <QDialog>
#include <QList>
#include <QSizeF>

class QDoubleSpinBox;
class QListWidget;
class QRadioButton;

/** Asks how big the board should be when its parts are arranged. */
class ArrangeDialog : public QDialog
{
	Q_OBJECT

public:
	// canLeave adds a choice to leave the parts where they are
	ArrangeDialog(const QString & title, const QString & text, const QSizeF & now, const QStringList & parts, bool canLeave, QWidget * parent = nullptr);

	bool leaveParts() const;
	// in millimeters; not valid means as small as possible
	QSizeF boardSize() const;
	// the numbers of the parts that belong at an edge of the board
	QList<int> edgeParts() const;
	void setEdgeParts(const QList<int> & parts);

protected:
	QSizeF m_now;
	QRadioButton * m_smallest = nullptr;
	QRadioButton * m_same = nullptr;
	QRadioButton * m_chosen = nullptr;
	QRadioButton * m_leave = nullptr;
	QDoubleSpinBox * m_width = nullptr;
	QDoubleSpinBox * m_height = nullptr;
	QListWidget * m_edgeParts = nullptr;
};

#endif
