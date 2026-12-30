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

#include "timedreadings.h"

#include "breadboardgridmodel.h"
#include "circuittext.h"
#include "connectors/connectoritem.h"
#include "items/itembase.h"
#include "simulation/simulator.h"
#include "simulatorreader.h"
#include "sketch/sketchwidget.h"

#include <QLocale>

#include <algorithm>
#include <cmath>

static constexpr double LitCurrent = 0.001;			// amps; an LED that never has this much is not really on
static constexpr double SteadyVolts = 0.005;
static constexpr double SteadyAmps = 0.00001;
static constexpr double SteadyPart = 0.01;			// of the largest value
static constexpr int FewestStepsPerCycle = 8;		// below this the readings miss the shape

static QString number(double value)
{
	return QLocale().toString(value, 'g', 3);
}

static ConnectorItem * probe(ItemBase * part, const QString & name)
{
	Q_FOREACH (ConnectorItem * connector, part->cachedConnectorItems()) {
		if (connector->connectorSharedName().compare(name, Qt::CaseInsensitive) == 0) return connector;
	}
	return nullptr;
}

static void subtract(std::vector<double> & values, const std::vector<double> & other)
{
	values.resize(std::min(values.size(), other.size()));
	for (size_t i = 0; i < values.size(); i++) values[i] -= other[i];
}

static std::pair<double, double> range(const TimedReadings::Signal & signal)
{
	const auto [low, high] = std::minmax_element(signal.values.begin(), signal.values.end());
	return { *low, *high };
}

TimedReadings::TimedReadings(Simulator * simulator, SketchWidget * sketch)
{
	if (simulator == nullptr || sketch == nullptr || !simulator->isWholeRunReady()) return;
	m_start = simulator->startTime();
	m_step = simulator->stepTime();
	m_count = int(simulator->lastStep()) + 1;

	QHash<long, ItemBase *> simulated;
	int scopes = 0;
	for (const QPointer<ItemBase> & part : simulator->simulatedParts()) {
		if (part.isNull()) continue;
		simulated.insert(part->id(), part);
		if (part->family().contains("oscilloscope", Qt::CaseInsensitive)) scopes++;
	}

	Q_FOREACH (ItemBase * part, CircuitText::parts(sketch)) {
		ItemBase * inSchematic = simulated.value(part->id());
		const QString name = BreadboardGridModel::partName(part);
		const QString family = part->family().toLower();
		Signal signal;
		signal.id = part->id();
		if (inSchematic != nullptr && family.contains("oscilloscope")) {
			ConnectorItem * com = probe(inSchematic, "com probe");
			const bool hasCom = com != nullptr && com->connectedToWires();
			const int channels = std::clamp(part->getProperty("channels").toInt(), 1, 4);
			for (int channel = 1; channel <= channels; channel++) {
				ConnectorItem * tip = probe(inSchematic, QString("v%1 probe").arg(channel));
				if (tip == nullptr || !tip->connectedToWires()) continue;
				signal.name = scopes > 1 ? tr("%1 channel %2", "oscilloscope name").arg(name).arg(channel) : tr("Channel %1").arg(channel);
				signal.channel = channel;
				signal.values = simulator->voltageVector(tip);
				if (hasCom) subtract(signal.values, simulator->voltageVector(com));
				else signal.note = tr("The COM probe of %1 is not connected, so its screen only shows noise").arg(name);
				add(signal);
			}
		}
		else if (inSchematic != nullptr && SimulatorReader::isLed(part)) {
			signal.name = name;
			signal.isCurrent = signal.isLight = true;
			signal.values = simulator->currentVector(inSchematic);
			add(signal);
		}
		else if (inSchematic != nullptr && family.contains("multimeter") && part->getProperty("variant").startsWith("voltmeter", Qt::CaseInsensitive)) {
			ConnectorItem * com = probe(inSchematic, "com probe"), * tip = probe(inSchematic, "v probe");
			if (com == nullptr || tip == nullptr || !com->connectedToWires() || !tip->connectedToWires()) continue;
			signal.name = name;
			signal.values = simulator->voltageVector(tip);
			subtract(signal.values, simulator->voltageVector(com));
			add(signal);
		}
		else if (inSchematic != nullptr && SimulatorReader::isMotor(part)) {
			ConnectorItem * first = probe(inSchematic, "pin 1"), * second = probe(inSchematic, "pin 2");
			if (first == nullptr || second == nullptr) continue;
			signal.name = name;
			signal.motorVolts = simulator->leastMotorVolts(inSchematic);
			signal.values = simulator->voltageVector(first);
			subtract(signal.values, simulator->voltageVector(second));
			add(signal);
		}
		else if (SimulatorReader::isBuzzer(part)) {
			ConnectorItem * plus = nullptr, * minus = nullptr;
			if (!SimulatorReader::plusAndMinus(part, plus, minus)) continue;
			auto at = [simulator](ConnectorItem * pin) {
				Q_FOREACH (ConnectorItem * joined, BreadboardGridModel::joinedTo(pin)) {
					const auto values = simulator->voltagesAt(joined->attachedToID(), joined->connectorSharedID());
					if (!values.empty()) return values;
				}
				return std::vector<double>();
			};
			signal.name = name;
			signal.isBuzzer = true;
			signal.values = at(plus);
			subtract(signal.values, at(minus));
			add(signal);
		}
	}
}

void TimedReadings::add(Signal signal)
{
	if (signal.values.empty()) return;
	signal.values.resize(std::min(signal.values.size(), size_t(m_count)));
	m_signals << signal;
}

bool TimedReadings::isSteady(const Signal & signal)
{
	const auto [low, high] = range(signal);
	return high - low < std::max(signal.isCurrent ? SteadyAmps : SteadyVolts, SteadyPart * std::max(std::abs(low), std::abs(high)));
}

std::vector<double> TimedReadings::levels(const Signal & signal)
{
	std::vector<double> result;
	if (signal.values.empty()) return result;
	const auto [low, high] = range(signal);
	const bool steady = isSteady(signal);
	result.reserve(signal.values.size());
	for (double value : signal.values) result.push_back(steady ? 0.5 : (value - low) / (high - low));
	return result;
}

QList<TimedReadings::Edge> TimedReadings::motorEdges(const Signal & signal) const
{
	const auto turning = [&signal](double volts) { return std::abs(volts) < signal.motorVolts ? 0 : volts > 0 ? 1 : -1; };
	QList<Edge> result;
	for (int i = 1; i < int(signal.values.size()); i++) {
		const int now = turning(signal.values[i]);
		if (now != turning(signal.values[i - 1])) result << Edge { i, timeAt(i), now != 0, now };
	}
	return result;
}

QList<TimedReadings::Edge> TimedReadings::edges(const Signal & signal) const
{
	if (signal.motorVolts > 0) return motorEdges(signal);
	// It has to go most of the way up or down to count, so that ripple does not.
	QList<Edge> result;
	if (signal.values.empty() || isSteady(signal)) return result;
	const auto [low, high] = range(signal);
	const double middle = (low + high) / 2, up = low + (high - low) * 0.7, down = low + (high - low) * (signal.isLight ? 0.1 : 0.3);	// a fading LED still shines
	const auto & v = signal.values;
	bool isHigh = v[0] > middle;
	int crossed = 0;
	for (int i = 1; i < int(v.size()); i++) {
		if (isHigh ? (v[i - 1] >= middle && v[i] < middle) : (v[i - 1] <= middle && v[i] > middle)) crossed = i;
		if (crossed == 0 || (isHigh ? v[i] > down : v[i] < up)) continue;
		const double part = (middle - v[crossed - 1]) / (v[crossed] - v[crossed - 1]);
		isHigh = !isHigh;
		result << Edge { i, timeAt(crossed - 1) + part * m_step, isHigh };
		crossed = 0;
	}
	return result;
}

QList<int> TimedReadings::switchSteps() const
{
	QList<int> result;
	for (const Signal & signal : m_signals) {
		for (const Edge & edge : edges(signal)) result << edge.step;
	}
	std::sort(result.begin(), result.end());
	result.erase(std::unique(result.begin(), result.end()), result.end());
	return result;
}

QStringList TimedReadings::switchesAt(int step) const { return switches(step, true); }
QStringList TimedReadings::switchesWithoutToneAt(int step) const { return switches(step, false); }

QStringList TimedReadings::switches(int step, bool withTones) const
{
	QStringList on, off, result;
	for (const Signal & signal : m_signals) {
		for (const Edge & edge : edges(signal)) {
			if (edge.step != step) continue;
			const bool isPart = signal.isLight || signal.motorVolts > 0 || signal.isBuzzer;
			if (isPart && edge.rising && !withTones) continue;
			if (isPart) (edge.rising ? on : off) << signal.name;
			else result << (edge.rising ? tr("%1 goes high") : tr("%1 goes low")).arg(signal.name);
		}
	}
	if (!off.isEmpty()) result.prepend(SimulatorReader::offText(off));
	if (!on.isEmpty()) result.prepend(SimulatorReader::onText(on));
	return result;
}

QList<long> TimedReadings::partsOnAt(int step) const
{
	QList<long> result;
	for (const Signal & signal : m_signals) {
		if (!signal.isLight && signal.motorVolts <= 0 && !signal.isBuzzer) continue;
		for (const Edge & edge : edges(signal)) if (edge.step == step && edge.rising) result << signal.id;
	}
	return result;
}

QStringList TimedReadings::channelsAt(int step) const
{
	QStringList result;
	for (const Signal & signal : m_signals) {
		if (signal.channel > 0) result << tr("%1 is at %2", "an oscilloscope channel, and volts").arg(signal.name, value(signal, step));
	}
	return result;
}

QString TimedReadings::seconds(double time)
{
	const double size = std::abs(time);
	if (size < 1e-12) return tr("0 seconds");
	if (size < 0.0009995) return tr("%1 microseconds").arg(QLocale().toString(time * 1e6, 'g', 4));
	if (size < 0.09995) return tr("%1 milliseconds").arg(QLocale().toString(time * 1000, 'g', 4));
	return time == 1 ? tr("1 second") : tr("%1 seconds").arg(QLocale().toString(time, 'g', 4));
}

static QString reading(const TimedReadings::Signal & signal, double value)
{
	return signal.isCurrent ? SimulatorReader::amps(value) : SimulatorReader::volts(value);
}

QString TimedReadings::value(const Signal & signal, int step) const
{
	return step >= 0 && step < int(signal.values.size()) ? reading(signal, signal.values[step]) : tr("no reading");
}

QString TimedReadings::describe(const Signal & signal) const
{
	const auto [low, high] = range(signal);
	const QList<Edge> all = edges(signal);
	const QString name = signal.name;
	const QString note = signal.note.isEmpty() ? QString() : ". " + signal.note;

	if (signal.isLight && high < LitCurrent) return tr("%1 is off the whole time").arg(name) + note;
	if (signal.motorVolts > 0) return describeMotor(signal, all) + note;
	if (all.isEmpty()) {
		if (isSteady(signal)) {
			return (signal.isLight ? tr("%1 is on the whole time, %2") : tr("%1 stays at %2")).arg(name, reading(signal, signal.values.back())) + note;
		}
		return tr("%1 goes from %2 at the start to %3 at the end").arg(name, reading(signal, signal.values.front()), reading(signal, signal.values.back())) + note;
	}

	const QString limits = tr("%1, between %2 and %3").arg(name, reading(signal, low), reading(signal, high));
	QList<double> rises;
	for (const Edge & edge : all) if (edge.rising) rises << edge.time;
	// the first cycle can be different while the circuit starts up
	QList<double> cycles;
	for (int i = 1; i < rises.count(); i++) cycles << rises[i] - rises[i - 1];
	if (cycles.count() > 2) cycles.removeFirst();
	const bool regular = !cycles.isEmpty()
		&& *std::max_element(cycles.begin(), cycles.end()) - *std::min_element(cycles.begin(), cycles.end()) < 0.1 * cycles.first() + m_step;

	if (!regular) {
		QStringList events;
		for (const Edge & edge : all.mid(0, 6)) {
			events << (signal.isLight ? (edge.rising ? tr("on at %1") : tr("off at %1"))
									  : (edge.rising ? tr("goes high at %1") : tr("goes low at %1"))).arg(seconds(edge.time));
		}
		if (all.count() > events.count()) events << tr("and %1 more changes").arg(all.count() - events.count());
		return tr("%1: %2").arg(limits, events.join(", ")) + note;
	}

	double cycle = 0;
	for (double length : cycles) cycle += length / cycles.count();
	const QString rate = cycle < 0.995 ? tr("%1 times a second").arg(number(1 / cycle)) : tr("once every %1").arg(seconds(cycle));

	// the shape, over whole cycles
	const double from = rises.last() - cycle * cycles.count(), to = rises.last();
	int inside = 0, atEnds = 0, above = 0;
	const double size = high - low;
	for (int i = 0; i < int(signal.values.size()); i++) {
		const double time = timeAt(i), v = signal.values[i];
		if (time < from || time >= to) continue;
		inside++;
		if (v > low + size / 2) above++;
		if (v > high - 0.15 * size || v < low + 0.15 * size) atEnds++;
	}
	const double ends = inside == 0 ? 0 : double(atEnds) / inside;
	const QString percent = QString::number(inside == 0 ? 0 : qRound(100.0 * above / inside));
	QString result;
	if (signal.isLight) result = tr("%1 blinks %2, and is on %3 percent of the time, with up to %4").arg(name, rate, percent, reading(signal, high));
	else if (ends > 0.8) result = tr("%1: a square wave, %2, high %3 percent of the time").arg(limits, rate, percent);
	else if (ends > 0.43 && ends < 0.6) result = tr("%1: a smooth wave, %2").arg(limits, rate);
	else if (ends < 0.4) result = tr("%1: a ramp up and down, %2").arg(limits, rate);
	else result = tr("%1: repeats %2").arg(limits, rate);
	if (cycle < FewestStepsPerCycle * m_step) {
		result += ". " + tr("This is too fast for these readings to be exact. Use an oscilloscope with a shorter time per division");
	}
	return result + note;
}

QString TimedReadings::describeMotor(const Signal & signal, const QList<Edge> & all) const
{
	const auto direction = [](int turning) { return turning > 0 ? tr("clockwise") : tr("counterclockwise"); };
	if (all.isEmpty()) {
		const double volts = signal.values.back();
		if (std::abs(volts) < signal.motorVolts) return tr("%1 is off the whole time").arg(signal.name);
		return tr("%1 is on the whole time, %2").arg(signal.name, direction(volts > 0 ? 1 : -1));
	}
	QStringList events;
	for (const Edge & edge : all.mid(0, 6)) {
		events << (edge.turning == 0 ? tr("off at %1").arg(seconds(edge.time)) : tr("on at %1, %2").arg(seconds(edge.time), direction(edge.turning)));
	}
	if (all.count() > events.count()) events << tr("and %1 more changes").arg(all.count() - events.count());
	return tr("%1: %2").arg(signal.name, events.join(", "));
}

QStringList TimedReadings::describeAll() const
{
	QStringList result;
	for (const Signal & signal : m_signals) result << describe(signal);
	return result;
}

QString TimedReadings::toCsv() const
{
	auto quoted = [](QString text) { return "\"" + text.replace("\"", "\"\"") + "\""; };
	QStringList line { quoted(tr("Time (seconds)")) };
	for (const Signal & signal : m_signals) line << quoted((signal.isCurrent ? tr("%1 (amps)") : tr("%1 (volts)")).arg(signal.name));
	QString result = line.join(",") + "\n";
	for (int i = 0; i < m_count; i++) {
		line = QStringList { QString::number(timeAt(i), 'g', 8) };
		for (const Signal & signal : m_signals) line << (i < int(signal.values.size()) ? QString::number(signal.values[i], 'g', 6) : QString());
		result += line.join(",") + "\n";
	}
	return result;
}
