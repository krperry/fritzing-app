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

#ifndef TIMEDREADINGS_H
#define TIMEDREADINGS_H

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

#include <vector>

class Simulator;
class SketchWidget;

/**
 * What a time-based run of the simulator worked out: the channels of an
 * oscilloscope, the current through LEDs, and the voltage at voltmeters, motors
 * and buzzers, at every step.
 */
class TimedReadings
{
	Q_DECLARE_TR_FUNCTIONS(TimedReadings)

public:
	struct Signal {
		QString name;
		QString note;				// something to know about the readings
		long id = 0;				// of its part
		bool isCurrent = false;		// amps, otherwise volts
		bool isLight = false;
		bool isBuzzer = false;
		double motorVolts = 0;		// a motor turns from this voltage, either way round
		int channel = 0;			// of an oscilloscope, from 1
		std::vector<double> values;
	};

	TimedReadings() = default;
	TimedReadings(Simulator * simulator, SketchWidget * sketch);

	const QList<Signal> & signalList() const { return m_signals; }
	int count() const { return m_count; }
	double timeAt(int step) const { return m_start + step * m_step; }

	/** One sentence on what a signal does, such as how often it repeats. */
	QString describe(const Signal & signal) const;
	QStringList describeAll() const;
	/** The steps at which any signal goes from low to high or back. */
	QList<int> switchSteps() const;
	/** What switches at one of those steps: "LED1 goes on". */
	QStringList switchesAt(int step) const;
	/** The same, without the parts that go on, which have a tone. */
	QStringList switchesWithoutToneAt(int step) const;
	/** The ids of the LEDs, motors and buzzers that go on at one of those steps. */
	QList<long> partsOnAt(int step) const;
	/** The voltage of each oscilloscope channel. The parts can say the rest themselves. */
	QStringList channelsAt(int step) const;
	QString value(const Signal & signal, int step) const;
	QString toCsv() const;

	static QString seconds(double time);
	static bool isSteady(const Signal & signal);
	/** The values as levels, from 0 for the lowest in the run to 1 for the highest. */
	static std::vector<double> levels(const Signal & signal);

protected:
	struct Edge { int step; double time; bool rising; int turning = 0; };	// a motor: 1 clockwise, -1 counterclockwise
	QList<Edge> edges(const Signal & signal) const;
	QString describeMotor(const Signal & signal, const QList<Edge> & all) const;
	QList<Edge> motorEdges(const Signal & signal) const;
	QStringList switches(int step, bool withTones) const;
	void add(Signal signal);

	QList<Signal> m_signals;
	double m_start = 0;
	double m_step = 0;
	int m_count = 0;
};

#endif
