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

	/** The ids of LEDs. In a run over time, a very dim one counts as off. */
	struct Lights { QList<long> lit, wentOn, wentOff, brightnessChanged; };
	/** What is different since the last time this was called. */
	QStringList changes(Lights & lights);
	/** The ids of every LED in the sketch, in the order of their names: LED2 before LED10. */
	QList<long> allLights() const;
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
	// The breadboard pins of a part with two of them. False if it has more or fewer.
	static bool plusAndMinus(ItemBase * part, ConnectorItem * & plus, ConnectorItem * & minus);

protected:
	struct State {
		QString text;		// "LED1 is on, 4.2 milliamps", empty if there is nothing to say
		QString kind;		// the same without numbers
		bool isSwitch = false;
		bool isLight = false;
		bool isLit = false;
		bool isDim = false;
	};
	State stateOf(ItemBase * part) const;
	bool voltageAt(ConnectorItem * connector, double & volts) const;
	bool voltageAcross(ItemBase * part, double & volts) const;	// from minus or the first pin to plus or the second

	QPointer<SketchWidget> m_sketch;
	QPointer<Simulator> m_simulator;
	QHash<long, State> m_states;
};

#endif
