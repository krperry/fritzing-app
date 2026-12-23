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

#include "partmaker.h"

#include "utils/folderutils.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QUuid>

#include <algorithm>
#include <cmath>

static constexpr double Tenth = 2.54;		// between two breadboard holes
static constexpr double LegRoom = 0.25;		// how much wider a hole is than its leg
static constexpr double BestRing = 0.45;		// copper around a hole
static constexpr double SmallestRing = 0.25;
static constexpr double SmallestGap = 0.35;		// between two pads
static constexpr double BreadboardLeg = 0.9;		// thicker legs do not go in

static QString number(double value) { return QString::number(value, 'f', 2).remove(QRegularExpression("\\.?0+$")); }
static bool isWhole(double value) { return std::abs(value - std::round(value)) < 0.02; }

QString PartMaker::pinName(int pin) const { return pins.at(pin).section(':', 0, 0).simplified(); }
QString PartMaker::pinNote(int pin) const { return pins.at(pin).section(':', 1).simplified(); }
int PartMaker::perRow() const { return shape == TwoRows ? int(pins.count()) / 2 : int(pins.count()); }

double PartMaker::hole() const
{
	return std::ceil((leg + LegRoom) * 10 - 0.001) / 10;
}

double PartMaker::ring() const
{
	double closest = perRow() > 1 ? spacing : 100;
	if (shape == TwoRows) closest = std::min(closest, rowSpacing);
	return std::min(BestRing, (closest - hole() - SmallestGap) / 2);
}

double PartMaker::breadboardStep() const { return std::max(1.0, std::round(spacing / Tenth)); }
double PartMaker::breadboardRows() const { return std::max(3.0, std::round(rowSpacing / Tenth)); }

PartMaker::Point PartMaker::place(int pin, double step, double rows) const
{
	const double half = (perRow() - 1) * step / 2;
	if (shape != TwoRows) return { pin * step - half, 0 };
	// like a chip seen from above: pin 1 at the lower left, then around
	if (pin < perRow()) return { pin * step - half, rows / 2 };
	return { half - (pin - perRow()) * step, -rows / 2 };
}

QString PartMaker::problem(Field & field) const
{
	field = TitleField;
	if (title.simplified().isEmpty()) return tr("Type a name for the part.");
	field = PinsField;
	if (pins.isEmpty()) return tr("Type the name of each pin, one on each line.");
	if (pins.count() > 64) return tr("This can make parts with up to 64 pins.");
	if (shape == TwoRows && (pins.count() < 4 || pins.count() % 2 != 0)) return tr("A part with two rows needs an even number of pins, and at least 4.");
	QSet<QString> names;
	for (int i = 0; i < pins.count(); i++) {
		const QString name = pinName(i).toLower();
		if (name.isEmpty()) return tr("Pin %1 has no name.").arg(i + 1);
		if (names.contains(name)) return tr("Two pins are named %1. Give each pin its own name, such as GND 1 and GND 2.").arg(pinName(i));
		names.insert(name);
	}
	if (ring() < SmallestRing) {
		field = (shape == TwoRows && rowSpacing < spacing) ? RowField : SpacingField;
		return tr("The legs are too close together. Legs %1 thick need holes %2 across, and there is not enough room between them for copper. Check the distance between the legs, and the thickness.").arg(number(leg), number(hole()));
	}
	field = NoField;
	return QString();
}

QStringList PartMaker::warnings() const
{
	QStringList result;
	if (perRow() > 1 && !isWhole(spacing / Tenth))
		result << tr("The legs do not line up with breadboard holes, which are 2.54 apart. The breadboard view shows them %1 apart. The circuit board uses your measurement.").arg(number(breadboardStep() * Tenth));
	if (shape == TwoRows && std::abs(breadboardRows() * Tenth - rowSpacing) > 0.06)
		result << tr("The two rows do not line up with a breadboard. The breadboard view shows them %1 apart. The circuit board uses your measurement.").arg(number(breadboardRows() * Tenth));
	if (leg > BreadboardLeg) result << tr("The legs are probably too thick to push into a breadboard.");
	if (shape == Round && (perRow() - 1) * spacing > length) result << tr("The legs are further apart than the body is wide. Check that the diameter is right.");
	return result;
}

QString PartMaker::report() const
{
	QStringList lines;
	lines << title.simplified();
	if (!description.simplified().isEmpty()) lines << description.simplified();
	lines << QString();
	if (shape == TwoRows) lines << tr("%1 pins in two rows, seen from above with pin 1 at the lower left. The numbers go right along the lower row, then back left along the upper row.").arg(pins.count());
	else if (pins.count() == 1) lines << tr("1 pin.");
	else lines << tr("%1 pins in one row, from left to right.").arg(pins.count());
	for (int i = 0; i < pins.count(); i++) {
		QString line = tr("Pin %1: %2").arg(i + 1).arg(pinName(i));
		if (!pinNote(i).isEmpty()) line += ", " + pinNote(i);
		if (i == 0) line += ". " + tr("It has a square pad on the board. The others are round.");
		lines << line;
	}
	lines << QString() << tr("In millimeters:");
	if (perRow() > 1) lines << tr("Legs are %1 apart, from middle to middle.").arg(number(spacing));
	if (shape == TwoRows) lines << tr("The two rows are %1 apart, from middle to middle.").arg(number(rowSpacing));
	lines << tr("Holes are %1 across, for legs up to %2 thick.").arg(number(hole()), number(leg));
	lines << tr("The copper around each hole is %1 across.").arg(number(hole() + 2 * ring()));
	if (shape == Round) lines << tr("The body is round, %1 across.").arg(number(length));
	else lines << tr("The body is %1 along the rows of legs and %2 the other way.").arg(number(length), number(width));
	const QStringList warned = warnings();
	if (!warned.isEmpty()) {
		lines << QString() << tr("Worth checking:");
		Q_FOREACH (const QString & text, warned) lines << "- " + text;
	}
	return lines.join("\n") + "\n";
}

QString PartMaker::breadboardSvg(const QString & layer) const
{
	// in hundredths of an inch, so breadboard holes are 10 apart
	const double step = breadboardStep() * 10;
	const double rows = shape == TwoRows ? breadboardRows() * 10 : 0;
	const double across = (perRow() - 1) * step + 10;
	const double w = std::max(across, length / Tenth * 10);
	const double h = shape == TwoRows ? rows + 3 : std::max(12.0, (shape == Round ? length : width) / Tenth * 10);
	const QString grey = "#8C8C8C";
	QString body, legs;
	for (int i = 0; i < pins.count(); i++) {
		const Point at = place(i, step, rows);
		const double x = w / 2 + at.x;
		if (shape == TwoRows) {
			const double y = at.y > 0 ? h - 3 : 0;
			legs += QString("<rect id='connector%1pin' x='%2' y='%3' width='3' height='3' fill='%4'/>\n").arg(i).arg(x - 1.5).arg(y).arg(grey);
		}
		else {
			// a leg that can be bent to another hole
			legs += QString("<rect id='connector%1pin' x='%2' y='%3' width='3' height='1' fill='none'/>\n").arg(i).arg(x - 1.5).arg(h - 1);
			legs += QString("<line id='connector%1leg' x1='%2' y1='%3' x2='%2' y2='%4' stroke='%5' stroke-width='2.7' stroke-linecap='round' fill='none'/>\n").arg(i).arg(x).arg(h).arg(h + 34).arg(grey);
		}
	}
	const double top = shape == TwoRows ? 3 : 0;
	const double bodyWidth = shape == Round ? std::max(across, length / Tenth * 10) : w;
	body = QString("<rect x='%1' y='%2' width='%3' height='%4' rx='%5' fill='#404040'/>\n").arg((w - bodyWidth) / 2).arg(top).arg(bodyWidth).arg(h - 2 * top).arg(shape == Round ? 5 : 1);
	body += QString("<circle cx='4' cy='%1' r='1.2' fill='#E6E6E6'/>\n").arg(h - top - 3);		// pin 1
	return QString("<?xml version='1.0' encoding='utf-8'?>\n<svg xmlns='http://www.w3.org/2000/svg' version='1.1' width='%1in' height='%2in' viewBox='0 0 %3 %4'>\n<g id='%5'>\n%6%7</g>\n</svg>\n")
		.arg(w / 100).arg(h / 100).arg(w).arg(h).arg(layer, legs, body);
}

QString PartMaker::schematicSvg() const
{
	const int left = perRow();
	int longest = 0;
	for (int i = 0; i < pins.count(); i++) longest = std::max(longest, int(pinName(i).length()));
	const double box = std::max(6.0, std::ceil((longest * (shape == TwoRows ? 2 : 1) + 3) * 0.75 / Tenth)) * Tenth;
	const double w = box + (shape == TwoRows ? 2 : 1) * Tenth + 0.254;
	const double h = (left + 1) * Tenth + 0.254;
	const double x = 0.127 + Tenth;
	QString text = QString("<rect x='%1' y='0.127' width='%2' height='%3' fill='#FFFFFF' stroke='#000000' stroke-width='0.254'/>\n").arg(x).arg(box).arg(h - 0.254);
	text += QString("<text x='%1' y='1.6' font-family='Droid Sans' font-size='1.3' fill='#000000' stroke='none' text-anchor='middle'>%2</text>\n").arg(x + box / 2).arg(title.simplified().toHtmlEscaped());
	for (int i = 0; i < pins.count(); i++) {
		const bool right = i >= left;
		const double y = 0.127 + Tenth * (right ? 2 * left - i : i + 1);
		const double end = right ? w - 0.127 : 0.127;
		const double edge = right ? x + box : x;
		text += QString("<line id='connector%1pin' x1='%2' y1='%3' x2='%4' y2='%3' stroke='#787878' stroke-width='0.247' stroke-linecap='round'/>\n").arg(i).arg(end).arg(y).arg(edge);
		text += QString("<rect id='connector%1terminal' x='%2' y='%3' width='0.0001' height='0.0001' fill='none' stroke='none'/>\n").arg(i).arg(end).arg(y);
		text += QString("<text x='%1' y='%2' font-family='Droid Sans' font-size='0.88' fill='#8C8C8C' stroke='none' text-anchor='middle'>%3</text>\n").arg((end + edge) / 2).arg(y - 0.37).arg(i + 1);
		text += QString("<text x='%1' y='%2' font-family='Droid Sans' font-size='1.23' fill='#787878' stroke='none' text-anchor='%3'>%4</text>\n").arg(edge + (right ? -0.7 : 0.7)).arg(y + 0.4).arg(right ? "end" : "start", pinName(i).toHtmlEscaped());
	}
	return QString("<?xml version='1.0' encoding='utf-8'?>\n<svg xmlns='http://www.w3.org/2000/svg' version='1.1' width='%1mm' height='%2mm' viewBox='0 0 %1 %2'>\n<g id='schematic'>\n%3</g>\n</svg>\n").arg(w).arg(h).arg(text);
}

QString PartMaker::pcbSvg() const
{
	const double pad = hole() + 2 * ring();
	const double line = 0.2;
	const double bodyHeight = shape == Round ? length : width;
	const double rows = shape == TwoRows ? rowSpacing : 0;
	// a dot marks pin 1, beside the lower left of the part
	const double dot = 0.3;
	const double halfWidth = std::max(length + line, (perRow() - 1) * spacing + pad) / 2 + 0.3 + 2 * dot + 0.1;
	const double halfHeight = std::max(bodyHeight + line, rows + pad) / 2 + 0.1;
	const QString silk = QString("fill='none' stroke='#FFFFFF' stroke-width='%1'").arg(line);
	QString copper;
	for (int i = 0; i < pins.count(); i++) {
		const Point at = place(i, spacing, rows);
		const double x = halfWidth + at.x, y = halfHeight + at.y, r = (hole() + ring()) / 2;
		const QString look = QString("fill='none' stroke='#F7BD13' stroke-width='%1'").arg(ring());
		copper += QString("<circle id='connector%1pad' cx='%2' cy='%3' r='%4' %5/>\n").arg(i).arg(x).arg(y).arg(r).arg(look);
		if (i == 0) copper += QString("<rect x='%1' y='%2' width='%3' height='%3' %4/>\n").arg(x - r).arg(y - r).arg(2 * r).arg(look);
	}
	QString outline;
	if (shape == Round) outline = QString("<circle cx='%1' cy='%2' r='%3' %4/>\n").arg(halfWidth).arg(halfHeight).arg(length / 2).arg(silk);
	else outline = QString("<rect x='%1' y='%2' width='%3' height='%4' %5/>\n").arg(halfWidth - length / 2).arg(halfHeight - width / 2).arg(length).arg(width).arg(silk);
	outline += QString("<circle cx='%1' cy='%2' r='%3' fill='#FFFFFF' stroke='none'/>\n").arg(dot + 0.1).arg(halfHeight + place(0, spacing, rows).y).arg(dot);
	return QString("<?xml version='1.0' encoding='utf-8'?>\n<svg xmlns='http://www.w3.org/2000/svg' version='1.1' width='%1mm' height='%2mm' viewBox='0 0 %1 %2'>\n<g id='copper0'><g id='copper1'>\n%3</g></g>\n<g id='silkscreen'>\n%4</g>\n</svg>\n")
		.arg(2 * halfWidth).arg(2 * halfHeight).arg(copper, outline);
}

QString PartMaker::partFile(const QString & id) const
{
	auto safe = [](const QString & text) { return text.simplified().toHtmlEscaped(); };
	QString xml = QString("<?xml version='1.0' encoding='UTF-8'?>\n<module fritzingVersion='1.0.0' moduleId='%1'>\n<version>1</version>\n<author>%2</author>\n<title>%3</title>\n<label>%4</label>\n<date>%5</date>\n<tags>")
		.arg(id, safe(author), safe(title), safe(label.isEmpty() ? tr("Part") : label), QDate::currentDate().toString(Qt::ISODate));
	Q_FOREACH (const QString & tag, tags.split(',', Qt::SkipEmptyParts)) xml += "<tag>" + safe(tag) + "</tag>";
	xml += "</tags>\n<properties>\n";
	xml += "<property name='family'>" + safe(title) + "</property>\n<property name='package'>THT</property>\n";
	if (perRow() > 1) xml += "<property name='pin spacing'>" + number(spacing) + " mm</property>\n";
	xml += "</properties>\n<description>" + safe(description) + "</description>\n<views>\n";
	const QList<QPair<QString, QStringList>> views {
		{ "icon", { "icon" } }, { "breadboard", { "breadboard" } }, { "schematic", { "schematic" } }, { "pcb", { "copper0", "silkscreen", "copper1" } }
	};
	for (const auto & view : views) {
		xml += QString("<%1View><layers image='%1/%2.svg'>").arg(view.first, id);
		Q_FOREACH (const QString & layer, view.second) xml += "<layer layerId='" + layer + "'/>";
		xml += QString("</layers></%1View>\n").arg(view.first);
	}
	xml += "</views>\n<connectors>\n";
	for (int i = 0; i < pins.count(); i++) {
		const QString pin = QString("connector%1").arg(i);
		xml += QString("<connector id='%1' name='%2' type='male'><description>%3</description><views>\n").arg(pin, safe(pinName(i)), safe(pinNote(i).isEmpty() ? pinName(i) : pinNote(i)));
		xml += QString("<breadboardView><p layer='breadboard' svgId='%1pin'%2/></breadboardView>\n").arg(pin, shape == TwoRows ? QString() : QString(" legId='%1leg'").arg(pin));
		xml += QString("<schematicView><p layer='schematic' svgId='%1pin' terminalId='%1terminal'/></schematicView>\n").arg(pin);
		xml += QString("<pcbView><p layer='copper0' svgId='%1pad'/><p layer='copper1' svgId='%1pad'/></pcbView>\n</views></connector>\n").arg(pin);
	}
	return xml + "</connectors>\n</module>\n";
}

QString PartMaker::save(const QString & path) const
{
	Field field;
	const QString wrong = problem(field);
	if (!wrong.isEmpty()) return wrong;

	QString id = title.simplified();
	id.replace(QRegularExpression("[^A-Za-z0-9]+"), "_");
	id = id.left(40) + "_" + QUuid::createUuid().toString(QUuid::Id128).left(12);

	QTemporaryDir folder;
	bool ok = folder.isValid();
	auto write = [&](const QString & name, const QString & text) {
		QFile file(folder.filePath(name));
		const QByteArray bytes = text.toUtf8();
		ok = ok && file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
	};
	write("part." + id + ".fzp", partFile(id));
	write("svg.icon." + id + ".svg", breadboardSvg("icon"));
	write("svg.breadboard." + id + ".svg", breadboardSvg("breadboard"));
	write("svg.schematic." + id + ".svg", schematicSvg());
	write("svg.pcb." + id + ".svg", pcbSvg());
	if (!ok || !FolderUtils::createZipAndSaveTo(QDir(folder.path()), path, QStringList())) return tr("The part file could not be written.");
	return QString();
}
