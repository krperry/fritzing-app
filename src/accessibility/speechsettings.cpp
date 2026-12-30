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

#include "speechsettings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QSettings>
#include <QVBoxLayout>

#include <algorithm>

static const QString HoleSetting = "breadboardGrid/holeSpeech";
static const QString ChangeSetting = "breadboardGrid/changeOutput";
static const QString SummarySetting = "breadboardGrid/speakRunSummary";
// from before there was one setting for both
static const QString OldWordsSetting = "breadboardGrid/speakDuringRun";
static const QString OldTonesSetting = "breadboardGrid/ledTones";
static const QString PlaySetting = "breadboardGrid/playFinishedRun";

SpeechSettings::HoleSpeech SpeechSettings::holeSpeech()
{
	return HoleSpeech(std::clamp(QSettings().value(HoleSetting, int(HoleAndStrip)).toInt(), int(HoleOnly), int(Everything)));
}

SpeechSettings::ChangeOutput SpeechSettings::changeOutput()
{
	const QSettings settings;
	const bool tones = settings.value(OldTonesSetting, true).toBool(), words = settings.value(OldWordsSetting, true).toBool();
	const ChangeOutput old = !tones ? WordsOnly : words ? TonesAndWords : TonesOnly;
	return ChangeOutput(std::clamp(settings.value(ChangeSetting, int(old)).toInt(), int(TonesAndWords), int(TonesOnly)));
}

bool SpeechSettings::speaksSummary() { return QSettings().value(SummarySetting, true).toBool(); }
bool SpeechSettings::playsFinishedRun() { return QSettings().value(PlaySetting, false).toBool(); }

SpeechSettings::SpeechSettings(QWidget * parent) : QDialog(parent)
{
	setWindowTitle(tr("Speech and Sound Settings"));
	auto * layout = new QVBoxLayout(this);
	auto * label = new QLabel(tr("When you move to a &hole, say:"), this);
	layout->addWidget(label);
	m_hole = new QComboBox(this);
	m_hole->addItem(tr("Short: only what is in the hole"));
	m_hole->addItem(tr("Normal: also what is in the same strip"));
	m_hole->addItem(tr("Long: also the kind of part, and everything in the strip"));
	m_hole->setCurrentIndex(int(holeSpeech()));
	label->setBuddy(m_hole);
	layout->addWidget(m_hole);

	auto * changesLabel = new QLabel(tr("When a part &turns on or off in the simulator, use:"), this);
	layout->addWidget(changesLabel);
	m_changes = new QComboBox(this);
	m_changes->addItem(tr("Tones and words"));
	m_changes->addItem(tr("Words only, such as LED3 on"));
	m_changes->addItem(tr("Tones only"));
	m_changes->setCurrentIndex(int(changeOutput()));
	changesLabel->setBuddy(m_changes);
	layout->addWidget(m_changes);

	auto add = [this, layout](const QString & text, bool on) {
		auto * box = new QCheckBox(text, this);
		box->setChecked(on);
		layout->addWidget(box);
		return box;
	};
	m_summary = add(tr("Say a s&ummary when a run over time ends"), speaksSummary());
	m_playRun = add(tr("&Play the first signal as sound when a run over time ends"), playsFinishedRun());

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &SpeechSettings::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	m_hole->setFocus();
}

void SpeechSettings::accept()
{
	QSettings settings;
	settings.setValue(HoleSetting, m_hole->currentIndex());
	settings.setValue(ChangeSetting, m_changes->currentIndex());
	settings.setValue(SummarySetting, m_summary->isChecked());
	settings.setValue(PlaySetting, m_playRun->isChecked());
	QDialog::accept();
}
