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

QList<long> SimulatorReader::allLights() const
{
	QList<ItemBase *> leds;
	if (m_sketch != nullptr) Q_FOREACH (ItemBase * part, CircuitText::parts(m_sketch)) if (isLed(part)) leds << part;
	QCollator order;
	order.setNumericMode(true);
	std::stable_sort(leds.begin(), leds.end(), [&order](ItemBase * a, ItemBase * b) {
		return order.compare(BreadboardGridModel::partName(a), BreadboardGridModel::partName(b)) < 0;
	});
	QList<long> result;
	for (ItemBase * led : leds) result << led->id();
	return result;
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
		state.isLight = true;
		state.isDim = result.current < Dim;
		if (result.overloaded) {
			state.isLit = true;
			set(tr("Warning: %1 has too much current and would burn out").arg(name), current);
			return state;
		}
		state.isLit = result.current > Lit;
		if (state.isLit) set(state.isDim ? tr("%1 is on, but very dim").arg(name) : tr("%1 is on").arg(name), current);
		else if (voltageAcross(part, across) && across < Backwards) set(tr("%1 is off, because it is the wrong way round").arg(name));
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
	if (family.contains("dc motor")) {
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

QStringList SimulatorReader::changes(Lights & lights)
{
	lights = Lights();
	QStringList warnings, result;
	if (m_sketch == nullptr || m_simulator == nullptr) return result;
	QHash<long, State> states;
	Q_FOREACH (ItemBase * part, CircuitText::parts(m_sketch)) {
		const State state = stateOf(part);
		const State before = m_states.value(part->id());
		states.insert(part->id(), state);
		const auto shines = [this](const State & s) { return s.isLit && !(s.isDim && m_simulator->isTimed()); };
		if (shines(state)) lights.lit << part->id();
		if (shines(state) != shines(before)) (shines(state) ? lights.wentOn : lights.wentOff) << part->id();
		else if (shines(state) && state.text != before.text) lights.brightnessChanged << part->id();
		// over time the numbers never stop changing
		const bool same = m_simulator->isTimed() ? state.kind == before.kind : state.text == before.text;
		if (same) continue;
		if (state.isSwitch) result.prepend(state.text);		// the cause before the effects
		else if (!state.text.isEmpty()) (state.text.startsWith(tr("Warning")) ? warnings : result) << state.text;
		else result << tr("%1 is no longer overloaded").arg(BreadboardGridModel::partName(part));
	}
	m_states = states;
	return warnings + result;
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
