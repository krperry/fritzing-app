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
static constexpr int Samples = SampleRate * 15 / 100;		// 150 ms
static constexpr int Fade = SampleRate / 100;				// avoids clicks
static constexpr double Loudness = 9000;					// of 32767
static constexpr double HighTone = 1047, LowTone = 440;		// Hz

static bool writeTone(const QString & path, double pitch)
{
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly)) return false;
	QDataStream out(&file);
	out.setByteOrder(QDataStream::LittleEndian);
	const quint32 bytes = Samples * 2;
	out.writeRawData("RIFF", 4);
	out << quint32(36 + bytes);
	out.writeRawData("WAVEfmt ", 8);
	out << quint32(16) << quint16(1) << quint16(1) << quint32(SampleRate) << quint32(SampleRate * 2) << quint16(2) << quint16(16);
	out.writeRawData("data", 4);
	out << bytes;
	for (int i = 0; i < Samples; i++) {
		const double level = std::min(1.0, std::min(i, Samples - i) / double(Fade));
		out << qint16(Loudness * level * std::sin(2 * 3.14159265358979 * pitch * i / SampleRate));
	}
	return out.status() == QDataStream::Ok;
}

void Accessibility::playTone(bool high)
{
	static QTemporaryDir folder;
	if (!folder.isValid()) return;
	const QString path = folder.filePath(high ? "on.wav" : "off.wav");
	if (!QFile::exists(path) && !writeTone(path, high ? HighTone : LowTone)) return;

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
		if (!program.isEmpty() && QProcess::startDetached(program, { path })) return;
	}
#endif
}
