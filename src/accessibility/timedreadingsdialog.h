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

#ifndef TIMEDREADINGSDIALOG_H
#define TIMEDREADINGSDIALOG_H

#include <QDialog>

#include "timedreadings.h"

class QCheckBox;
class QComboBox;
class QTableView;

/** The results of a time-based run: in words, as a table, and as sound. */
class TimedReadingsDialog : public QDialog
{
	Q_OBJECT

public:
	TimedReadingsDialog(const TimedReadings & readings, int step, const QString & fileName, QWidget * parent = nullptr);
	~TimedReadingsDialog();

	QString savedFile() const { return m_savedFile; }

	/** Hear a signal from left to right. A higher pitch is a higher value. */
	static void play(const TimedReadings::Signal & signal, double seconds);

protected:
	void playChosen();
	void save();
	void goToRow(int step);

	TimedReadings m_readings;
	QString m_fileName;
	QString m_savedFile;
	QTableView * m_table = nullptr;
	QCheckBox * m_onlySwitches = nullptr;
	QComboBox * m_signal = nullptr;
	QComboBox * m_speed = nullptr;
};

#endif
