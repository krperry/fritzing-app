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

#include "simulatorreader.h"

#include "breadboardgridmodel.h"
#include "circuittext.h"
#include "connectors/connectoritem.h"
#include "items/itembase.h"
#include "simulation/simulator.h"
#include "sketch/sketchwidget.h"

#include <QCollator>
#include <QLocale>

#include <algorithm>
#include <cmath>

static constexpr double Lit = 0.00005;			// amps; less than this gives no light worth mentioning
static constexpr double Dim = 0.001;
static constexpr size_t StepsToFullLight = 20;	// a small part of a second when it plays
static constexpr double Backwards = -0.5;		// volts
static constexpr double BuzzerVolts = 1.5;		// the least that common small buzzers need

static QString number(double value)
{
	return QLocale().toString(value, 'g', std::abs(value) < 999.5 ? 3 : 6);
}

QString SimulatorReader::volts(double value)
{
	const double size = std::abs(value);
	if (size < 0.0005) return tr("0 volts");
	return size < 0.9995 ? tr("%1 millivolts").arg(number(value * 1000)) : tr("%1 volts").arg(number(value));
}

QString SimulatorReader::amps(double value)
{
	const double size = std::abs(value);
	if (size < 0.0000005) return tr("no current");
	if (size < 0.0009995) return tr("%1 microamps").arg(number(size * 1000000));
	return size < 0.9995 ? tr("%1 milliamps").arg(number(size * 1000)) : tr("%1 amps").arg(number(size));
}

SimulatorReader::SimulatorReader(SketchWidget * sketch) : m_sketch(sketch)
{
}

void SimulatorReader::setSimulator(Simulator * simulator)
{
	m_simulator = simulator;
	forget();
}

bool SimulatorReader::isRunning() const
{
	return m_simulator != nullptr && m_simulator->isSimulating();
}

void SimulatorReader::forget()
{
	m_states.clear();
}

bool SimulatorReader::voltageAt(ConnectorItem * connector, double & volts) const
{
	if (connector == nullptr || !isRunning()) return false;
	// the simulator knows the pins of parts, not the holes
	Q_FOREACH (ConnectorItem * joined, BreadboardGridModel::joinedTo(connector)) {
		if (m_simulator->voltageAt(joined->attachedToID(), joined->connectorSharedID(), volts)) return true;
	}
	return false;
}

bool SimulatorReader::isBuzzer(ItemBase * part)
{
	return part->family().contains("piezo", Qt::CaseInsensitive) || part->title().contains("buzzer", Qt::CaseInsensitive);
}

bool SimulatorReader::isLed(ItemBase * part)
{
	return part->family().contains("led", Qt::CaseInsensitive) && !part->family().contains("oled", Qt::CaseInsensitive);
}

bool SimulatorReader::isMotor(ItemBase * part)
{
	return part->family().contains("dc motor", Qt::CaseInsensitive);
}

bool SimulatorReader::hasLights() const
{
	if (m_sketch == nullptr) return false;
	const auto parts = CircuitText::parts(m_sketch);
	return std::any_of(parts.begin(), parts.end(), isLed);
}

QList<SimulatorReader::Tone> SimulatorReader::tones() const
{
	QList<Tone> result;
	if (m_sketch == nullptr) return result;
	QList<ItemBase *> kinds[3];
	Q_FOREACH (ItemBase * part, CircuitText::parts(m_sketch)) {
		// in the same order as stateOf looks at them
		if (isBuzzer(part)) kinds[2] << part;
		else if (isLed(part)) kinds[0] << part;
		else if (isMotor(part)) kinds[1] << part;
	}
	QCollator order;
	order.setNumericMode(true);
	for (int kind = 0; kind < 3; kind++) {
		QList<ItemBase *> & parts = kinds[kind];
		std::stable_sort(parts.begin(), parts.end(), [&order](ItemBase * a, ItemBase * b) {
			return order.compare(BreadboardGridModel::partName(a), BreadboardGridModel::partName(b)) < 0;
		});
		for (int i = 0; i < parts.count(); i++) result << Tone { long(parts.at(i)->id()), i, int(parts.count()), kind + 1 };
	}
	return result;
}

static QString listed(const QStringList & names)
{
	if (names.count() < 2) return names.join(QString());
	return SimulatorReader::tr("%1 and %2", "the end of a list of parts").arg(names.mid(0, names.count() - 1).join(", "), names.last());
}

QString SimulatorReader::onText(const QStringList & names) { return tr("%1 on", "one or more parts").arg(listed(names)); }
QString SimulatorReader::offText(const QStringList & names) { return tr("%1 off", "one or more parts").arg(listed(names)); }

QString SimulatorReader::inWords(const QList<Change> & changes)
{
	QStringList warnings, causes, on, off, others;
	for (const Change & change : changes) {
		switch (change.kind) {
		case Change::Warning: warnings << change.text; break;
		case Change::Cause: causes << change.text; break;		// before the effects
		case Change::On: on << change.text; break;
		case Change::Off: off << change.text; break;
		case Change::Recovered:
		case Change::Other: others << change.text; break;
		}
	}
	QStringList result = warnings + causes;
	if (!on.isEmpty()) result << onText(on);
	if (!off.isEmpty()) result << offText(off);
	result += others;
	return result.isEmpty() ? QString() : result.join(". ") + ".";
}

double SimulatorReader::lightCurrent(long id, bool goingOn) const
{
	if (!isRunning()) return 0;
	const double now = m_simulator->resultOf(id).current;
	double result = std::isnan(now) ? 0 : now;
	if (!goingOn || !m_simulator->isTimed()) return result;
	for (const QPointer<ItemBase> & part : m_simulator->simulatedParts()) {
		if (part.isNull() || part->id() != id) continue;
		const std::vector<double> values = m_simulator->currentVector(part);
		const size_t first = m_simulator->currentStep(), last = std::min(values.size(), first + StepsToFullLight);
		for (size_t i = first; i < last; i++) result = std::max(result, values[i]);
		break;
	}
	return result;
}

bool SimulatorReader::plusAndMinus(ItemBase * part, ConnectorItem * & plus, ConnectorItem * & minus)
{
	const QList<ConnectorItem *> pins = BreadboardGridModel::pinsInOrder(part);
	if (pins.count() != 2) return false;
	plus = pins.at(1);
	minus = pins.at(0);
	const QString first = minus->connectorSharedName().toLower();
	if (first == "+" || first == "anode") std::swap(plus, minus);
	return true;
}

bool SimulatorReader::voltageAcross(ItemBase * part, double & volts) const
{
	ConnectorItem * plus = nullptr, * minus = nullptr;
	if (!plusAndMinus(part, plus, minus)) return false;
	double high = 0, low = 0;
	if (!voltageAt(plus, high) || !voltageAt(minus, low)) return false;
	volts = high - low;
	return true;
}

SimulatorReader::State SimulatorReader::stateOf(ItemBase * part) const
{
	State state;
	const QString name = BreadboardGridModel::partName(part);
	const QString family = part->family().toLower();
	const auto set = [&state](const QString & kind, const QString & numbers = QString()) {
		state.kind = kind;
		state.text = numbers.isEmpty() ? kind : tr("%1, %2", "what a part does, and its current or voltage").arg(kind, numbers);
	};

	const QString switchStatus = part->getProperty("switch status");
	if (!switchStatus.isEmpty()) {
		state.isSwitch = true;
		set(tr("%1 is %2", "a switch, and pressed or released").arg(name, ItemBase::translatePropertyName(switchStatus.toLower())));
		return state;
	}

	QString knob = part->getProperty("knob status");
	if (!knob.isEmpty() && !m_simulator->resultOf(part->id()).overloaded) {
		state.isSwitch = true;
		set(tr("%1 is at %2 percent", "a potentiometer").arg(name, knob.remove('%').trimmed()));
		return state;
	}

	double across = 0;
	if (isBuzzer(part)) {
		// Fritzing cannot simulate this, but the voltage across it is known
		// when it is beside parts that it can.
		if (!voltageAcross(part, across)) return state;
		state.turnsOn = true;
		state.isOn = across >= BuzzerVolts;
		state.isPlain = across > -BuzzerVolts;
		if (across >= BuzzerVolts) set(tr("%1 would buzz").arg(name), volts(across));
		else if (across <= -BuzzerVolts) set(tr("%1 has its plus and minus the wrong way round, so many buzzers would stay silent").arg(name));
		else set(tr("%1 is silent").arg(name));
		return state;
	}

	const auto result = m_simulator->resultOf(part->id());
	if (!result.simulated) return state;
	const bool hasCurrent = !std::isnan(result.current);
	const QString current = hasCurrent ? amps(result.current) : QString();

	if (isLed(part)) {
		if (!hasCurrent) return state;
		state.isLight = state.turnsOn = true;
		state.isDim = result.current < Dim;
		if (result.overloaded) {
			state.isOn = true;
			set(tr("Warning: %1 has too much current and would burn out").arg(name), current);
			return state;
		}
		state.isOn = result.current > Lit;
		state.isPlain = !state.isDim || !state.isOn;
		if (state.isOn) set(state.isDim ? tr("%1 is on, but very dim").arg(name) : tr("%1 is on").arg(name), current);
		else if (voltageAcross(part, across) && across < Backwards) {
			state.isPlain = false;
			set(tr("%1 is off, because it is the wrong way round").arg(name));
		}
		else set(tr("%1 is off").arg(name));
		return state;
	}
	if (family.contains("multimeter")) {
		if (result.screen.isEmpty()) return state;
		if (result.screen == "ERR") {
			set(tr("%1 shows an error. Check which of its probes are connected").arg(name));
			return state;
		}
		const QString variant = part->getProperty("variant").toLower();
		if (std::isnan(result.reading) || std::isinf(result.reading)) set(tr("%1 has no reading").arg(name));
		else {
			set(tr("%1 reads").arg(name));
			const QString value = variant.startsWith("voltmeter") ? volts(result.reading)
				: variant.startsWith("ammeter") ? ((result.reading < -0.0000005 ? tr("minus ") : QString()) + amps(result.reading))
				: (result.reading >= 1000000 ? tr("%1 megaohms").arg(number(result.reading / 1000000))
				   : result.reading >= 1000 ? tr("%1 kilohms").arg(number(result.reading / 1000)) : tr("%1 ohms").arg(number(result.reading)));
			state.text = state.kind + " " + value;
		}
		return state;
	}
	if (isMotor(part)) {
		state.turnsOn = true;
		state.isOn = result.overloaded || result.turning != 0;
		state.isPlain = !result.overloaded;
		if (result.overloaded) set(tr("Warning: %1 has too much voltage").arg(name));
		else if (result.turning == 0) set(tr("%1 is stopped").arg(name));
		else set(result.turning > 0 ? tr("%1 is turning clockwise").arg(name) : tr("%1 is turning counterclockwise").arg(name));
		return state;
	}
	if (family.contains("battery") || family.contains("voltage source")) {
		if (result.overloaded) {
			state.kind = tr("Warning: %1 is overloaded").arg(name);
			state.text = tr("%1, %2. Look for a short circuit").arg(state.kind, current);
		}
		return state;
	}
	if (result.overloaded) {
		if (family.contains("capacitor")) set(tr("Warning: %1 has too much voltage, or is the wrong way round").arg(name));
		else set(tr("Warning: %1 has more power than it can take and would overheat").arg(name), current);
	}
	return state;
}

QList<SimulatorReader::Change> SimulatorReader::changes(Active & active)
{
	active = Active();
	QList<Change> result;
	if (m_sketch == nullptr || m_simulator == nullptr) return result;
	const bool timed = m_simulator->isTimed();
	const auto isOn = [timed](const State & s) { return s.isOn && !(s.isLight && s.isDim && timed); };
	QHash<long, State> states;
	Q_FOREACH (ItemBase * part, CircuitText::parts(m_sketch)) {
		const long id = long(part->id());
		const State state = stateOf(part);
		const State before = m_states.value(id);
		states.insert(id, state);
		const bool on = isOn(state), wasOn = isOn(before);
		if (on) active.on << id;
		if (on != wasOn) (on ? active.wentOn : active.wentOff) << id;
		else if (on && state.isLight && state.text != before.text) active.brightnessChanged << id;

		// over time the numbers never stop changing
		const bool same = timed ? state.kind == before.kind : state.text == before.text;
		if (same && on == wasOn) continue;
		const QString name = BreadboardGridModel::partName(part);
		const bool warns = state.text.startsWith(tr("Warning"));
		if (warns) result << Change { id, Change::Warning, state.text };
		else if (state.isSwitch) result << Change { id, Change::Cause, state.text };
		// a fading LED goes through more than on and off, which is too much to say as it plays
		else if (state.turnsOn && on != wasOn && (state.isPlain || (timed && state.isLight))) result << Change { id, on ? Change::On : Change::Off, name };
		else if (timed && state.isLight && !on && !wasOn) continue;
		else if (!state.text.isEmpty()) result << Change { id, Change::Other, state.text };
		else if (!before.text.isEmpty()) result << Change { id, Change::Recovered, tr("%1 is no longer overloaded").arg(name) };
	}
	m_states = states;
	return result;
}

QString SimulatorReader::summary(const QStringList & more) const
{
	if (m_sketch == nullptr || !isRunning()) return tr("The simulator is not running. Press X to start it.");
	QStringList warnings, result, leftOut;
	Q_FOREACH (ItemBase * part, CircuitText::parts(m_sketch)) {
		const State state = stateOf(part);
		if (!state.text.isEmpty()) (state.text.startsWith(tr("Warning")) ? warnings : result) << state.text;
		else if (!m_simulator->resultOf(part->id()).simulated) leftOut << BreadboardGridModel::partName(part);
	}
	result = warnings + result + more;
	if (result.isEmpty()) result << tr("No part here lights up, turns or shows a reading. Press V at a hole to hear its voltage");
	if (!leftOut.isEmpty()) result << tr("Not simulated: %1").arg(leftOut.join(", "));
	return result.join(". ") + ".";
}

QString SimulatorReader::reading(ConnectorItem * connector, const QString & name, ItemBase * part) const
{
	if (!isRunning()) return tr("The simulator is not running. Press X to start it.");
	QStringList result;
	double value = 0;
	if (connector != nullptr) {
		result << (voltageAt(connector, value) ? tr("%1 is at %2").arg(name, volts(value))
											   : tr("%1 has no voltage reading, because it is not joined to a part that is being simulated").arg(name));
	}
	if (part != nullptr) {
		const QString partName = BreadboardGridModel::partName(part);
		const auto simulated = m_simulator->resultOf(part->id());
		QStringList details;
		if (voltageAcross(part, value)) details << tr("%1 across it").arg(volts(std::abs(value)));
		if (simulated.simulated && !std::isnan(simulated.current)) details << tr("%1 through it").arg(amps(simulated.current));
		if (!details.isEmpty()) result << tr("%1 has %2").arg(partName, details.join(tr(" and ")));
		if (simulated.overloaded) result << stateOf(part).text;
	}
	return result.isEmpty() ? tr("There is nothing to read here") : result.join(". ") + ".";
}
