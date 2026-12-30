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

#ifndef SPEECHSETTINGS_H
#define SPEECHSETTINGS_H

#include <QDialog>

class QCheckBox;
class QComboBox;

/** What the breadboard grid says and plays, and a dialog to choose it. */
class SpeechSettings : public QDialog
{
	Q_OBJECT

public:
	enum HoleSpeech { HoleOnly, HoleAndStrip, Everything };
	static HoleSpeech holeSpeech();
	/** How to say that a part turns on or off while the simulator runs. */
	enum ChangeOutput { TonesAndWords, WordsOnly, TonesOnly };
	static ChangeOutput changeOutput();
	static bool usesWords() { return changeOutput() != TonesOnly; }
	static bool usesTones() { return changeOutput() != WordsOnly; }
	static bool speaksSummary();
	static bool playsFinishedRun();

	explicit SpeechSettings(QWidget * parent);
	void accept() override;

protected:
	QComboBox * m_hole = nullptr;
	QComboBox * m_changes = nullptr;
	QCheckBox * m_summary = nullptr;
	QCheckBox * m_playRun = nullptr;
};

#endif
