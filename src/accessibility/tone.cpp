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

#include "tone.h"

#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>

#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#endif

static constexpr int SampleRate = 22050;
static constexpr int Fade = SampleRate / 100;				// avoids clicks
static constexpr double Loudness = 9000;					// of 32767

static constexpr double LowestPitch = 200, HighestPitch = 1000;		// Hz, of levels

static constexpr double BeepGap = 0.05;		// seconds, inside a group

// Pitches sound equally far apart when each is the same number of times the one before.
static constexpr double FirstPitch = 350, LastPitch = 3700, PitchRatio = 1.8;

double Accessibility::levelPitch(double level)
{
	return LowestPitch * std::pow(HighestPitch / LowestPitch, std::clamp(level, 0.0, 1.0));
}

double Accessibility::distinctPitch(int index, int count)
{
	const double ratio = count < 2 ? PitchRatio : std::min(PitchRatio, std::pow(LastPitch / FirstPitch, 1.0 / (count - 1)));
	return FirstPitch * std::pow(ratio, index);
}

/** From silent at both ends to full loudness between them, without clicks. */
static double faded(int sample, int samples)
{
	return std::min(1.0, std::min(sample, samples - sample) / double(Fade));
}

/** pitchAt gives the pitch at each sample, and loudnessAt how loud it is, up to 2. */
template <typename Pitch, typename Level>
static bool writeSound(const QString & path, int samples, Pitch pitchAt, Level loudnessAt)
{
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly)) return false;
	QDataStream out(&file);
	out.setByteOrder(QDataStream::LittleEndian);
	const quint32 bytes = samples * 2;
	out.writeRawData("RIFF", 4);
	out << quint32(36 + bytes);
	out.writeRawData("WAVEfmt ", 8);
	out << quint32(16) << quint16(1) << quint16(1) << quint32(SampleRate) << quint32(SampleRate * 2) << quint16(2) << quint16(16);
	out.writeRawData("data", 4);
	out << bytes;
	double phase = 0;
	for (int i = 0; i < samples; i++) {
		out << qint16(Loudness * loudnessAt(i) * std::sin(phase));
		phase = std::fmod(phase + 2 * 3.14159265358979 * pitchAt(i) / SampleRate, 2 * 3.14159265358979);
	}
	return out.status() == QDataStream::Ok;
}

static QString soundPath(const QString & name)
{
	static QTemporaryDir folder;
	return folder.isValid() ? folder.filePath(name) : QString();
}

#ifndef Q_OS_WIN
static qint64 levelsPlayer = 0;		// the process that plays them
#endif

static qint64 playFile(const QString & path)
{
#if defined(Q_OS_WIN)
	PlaySoundW(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(path).utf16()), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#else
#if defined(Q_OS_MACOS)
	const QStringList players { "afplay" };
#else
	const QStringList players { "paplay", "pw-play", "aplay" };
#endif
	for (const QString & player : players) {
		const QString program = QStandardPaths::findExecutable(player);
		qint64 process = 0;
		if (!program.isEmpty() && QProcess::startDetached(program, { path }, QString(), &process)) return process;
	}
#endif
	return 0;
}

/** Play a file that stopSound can stop. */
static void playStoppable(const QString & path)
{
#ifdef Q_OS_WIN
	playFile(path);
#else
	levelsPlayer = playFile(path);
#endif
}

void Accessibility::playLevels(const std::vector<double> & levels, double seconds)
{
	const QString path = soundPath("levels.wav");
	const int samples = int(seconds * SampleRate);
	if (path.isEmpty() || levels.empty() || samples <= 0) return;
	stopSound();		// before its file is replaced
	const auto pitchAt = [&levels, samples](int i) {
		const size_t at = std::min(levels.size() - 1, size_t(double(i) / samples * levels.size()));
		return levelPitch(levels[at]);
	};
	if (writeSound(path, samples, pitchAt, [samples](int i) { return faded(i, samples); })) playStoppable(path);
}

static std::vector<Accessibility::Beeps> * recorded = nullptr;

void Accessibility::recordBeeps(std::vector<Beeps> * record) { recorded = record; }

double Accessibility::playBeeps(const std::vector<Beeps> & groups, double gap)
{
	const QString path = soundPath("levels.wav");
	std::vector<double> pitches;		// of each sample
	std::vector<double> loudness;
	const auto add = [&pitches, &loudness](double seconds, double pitch, double loud) {
		const int samples = int(seconds * SampleRate);
		for (int i = 0; i < samples; i++) {
			pitches.push_back(pitch);
			loudness.push_back(loud * faded(i, samples));
		}
	};
	for (const Beeps & group : groups) {
		if (!pitches.empty()) add(gap, 0, 0);
		for (int i = 0; i < group.count; i++) {
			if (i > 0) add(BeepGap, 0, 0);
			add(group.seconds, group.pitch, group.loudness);
		}
	}
	if (path.isEmpty() || pitches.empty()) return 0;
	if (recorded != nullptr) {
		recorded->insert(recorded->end(), groups.begin(), groups.end());
		return double(pitches.size()) / SampleRate;
	}
	stopSound();		// before its file is replaced
	if (!writeSound(path, int(pitches.size()), [&pitches](int i) { return pitches[i]; }, [&loudness](int i) { return loudness[i]; })) return 0;
	playStoppable(path);
	return double(pitches.size()) / SampleRate;
}

void Accessibility::stopSound()
{
#ifdef Q_OS_WIN
	PlaySoundW(nullptr, nullptr, 0);
#else
	// It may have finished, and its number been given to something else,
	// so only stop a program that is still playing this file.
	if (levelsPlayer != 0) QProcess::execute("pkill", { "-f", soundPath("levels.wav") });
	levelsPlayer = 0;
#endif
}
