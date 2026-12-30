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

#ifndef SIMULATORREADER_H
#define SIMULATORREADER_H

#include <QCoreApplication>
#include <QHash>
#include <QPointer>
#include <QStringList>

#include "simulation/simulator.h"

class ConnectorItem;
class ItemBase;
class SketchWidget;

/**
 * Puts the results of the simulator, which are only drawn in the picture,
 * into words.
 */
class SimulatorReader
{
	Q_DECLARE_TR_FUNCTIONS(SimulatorReader)

public:
	explicit SimulatorReader(SketchWidget * sketch);
	void setSimulator(Simulator * simulator);
	bool isRunning() const;

	/** The ids of LEDs, motors and buzzers. In a run over time, a very dim LED counts as off. */
	struct Active { QList<long> on, wentOn, wentOff, brightnessChanged; };
	/** Something that a part did. */
	struct Change {
		enum Kind { Warning, Recovered, Cause, On, Off, Other };
		long id = 0;
		Kind kind = Other;
		QString text;		// for on and off, only the name of the part
	};
	/** What is different since the last time this was called. */
	QList<Change> changes(Active & active);
	/** "Warning: ... S1 is pressed. LED3, LED5 and M4 on." Empty if there are none. */
	static QString inWords(const QList<Change> & changes);
	static QString onText(const QStringList & names);
	static QString offText(const QStringList & names);

	/** The tone of a part that turns on and off: LEDs beep once, motors twice, buzzers three times. */
	struct Tone { long id; int index; int count; int beeps; };
	/** In the order of the names, LED2 before LED10. LEDs come first, then motors. */
	QList<Tone> tones() const;
	bool hasLights() const;
	/** The amps through an LED now. If it is just going on, what it gets to a moment later. */
	double lightCurrent(long id, bool goingOn) const;
	void forget();

	/** Every part that does something, and the parts that were left out. */
	QString summary(const QStringList & more = QStringList()) const;
	/** The voltage at a hole or pin, and the current through a part there. */
	QString reading(ConnectorItem * connector, const QString & name, ItemBase * part) const;

	static QString volts(double value);
	static QString amps(double value);
	static bool isBuzzer(ItemBase * part);
	static bool isLed(ItemBase * part);
	static bool isMotor(ItemBase * part);
	// The breadboard pins of a part with two of them. False if it has more or fewer.
	static bool plusAndMinus(ItemBase * part, ConnectorItem * & plus, ConnectorItem * & minus);

protected:
	struct State {
		QString text;		// "LED1 is on, 4.2 milliamps", empty if there is nothing to say
		QString kind;		// the same without numbers
		bool isSwitch = false;
		bool isLight = false;
		bool isDim = false;
		bool turnsOn = false;		// an LED, motor or buzzer that can be read
		bool isOn = false;
		bool isPlain = false;		// "on" or "off" says it all
	};
	State stateOf(ItemBase * part) const;
	bool voltageAt(ConnectorItem * connector, double & volts) const;
	bool voltageAcross(ItemBase * part, double & volts) const;	// from minus or the first pin to plus or the second

	QPointer<SketchWidget> m_sketch;
	QPointer<Simulator> m_simulator;
	QHash<long, State> m_states;
};

#endif
