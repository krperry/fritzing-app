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

#include "boardfiles.h"

#include "breadboardgridmodel.h"
#include "connectors/connectoritem.h"
#include "items/itembase.h"
#include "sketch/pcbsketchwidget.h"
#include "svg/gerbergenerator.h"
#include "utils/folderutils.h"
#include "utils/graphicsutils.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>

static constexpr double GerberUnits = 1000000;		// to an inch
static constexpr double DrillUnits = 10000;
static constexpr double SizeTolerance = 0.02;		// inches; the outline is a line with a width
static constexpr double HoleTolerance = 0.01;

static QString mm(double inches)
{
	return QString::number(std::round(inches * 254) / 10);
}

static QList<QPointF> points(const QByteArray & data, double units)
{
	static const QRegularExpression pattern("X(-?\\d+)Y(-?\\d+)");
	QList<QPointF> result;
	auto matches = pattern.globalMatch(QString::fromLatin1(data));
	while (matches.hasNext()) {
		const auto match = matches.next();
		result.append(QPointF(match.captured(1).toDouble() / units, match.captured(2).toDouble() / units));
	}
	return result;
}

static QRectF boundsOf(const QList<QPointF> & all)
{
	if (all.isEmpty()) return QRectF();
	QPointF low = all.first(), high = all.first();
	Q_FOREACH (const QPointF & point, all) {
		low = QPointF(qMin(low.x(), point.x()), qMin(low.y(), point.y()));
		high = QPointF(qMax(high.x(), point.x()), qMax(high.y(), point.y()));
	}
	return QRectF(low, high);
}

QStringList BoardFiles::check(const QHash<QString, QByteArray> & files, const Expected & expected, QString & summary)
{
	struct Layer { QString suffix; QString name; bool top; bool needed; };
	const QList<Layer> layers {
		{ GerberGenerator::OutlineSuffix, tr("board outline"), false, true },
		{ GerberGenerator::CopperTopSuffix, tr("top copper"), true, true },
		{ GerberGenerator::CopperBottomSuffix, tr("bottom copper"), false, true },
		{ GerberGenerator::MaskTopSuffix, tr("top solder mask"), true, true },
		{ GerberGenerator::MaskBottomSuffix, tr("bottom solder mask"), false, true },
		{ GerberGenerator::SilkTopSuffix, tr("top printing"), false, false },
		{ GerberGenerator::SilkBottomSuffix, tr("bottom printing"), false, false },
		{ GerberGenerator::PasteMaskTopSuffix, tr("top solder paste"), true, false },
		{ GerberGenerator::PasteMaskBottomSuffix, tr("bottom solder paste"), false, false },
	};

	QStringList problems, found;
	const QRectF outline = boundsOf(points(files.value(GerberGenerator::OutlineSuffix), GerberUnits));
	const QRectF room = outline.adjusted(-SizeTolerance, -SizeTolerance, SizeTolerance, SizeTolerance);
	for (const Layer & layer : layers) {
		if (layer.top && !expected.twoLayers) continue;
		if (!files.contains(layer.suffix)) {
			if (layer.needed) problems << tr("The %1 file is missing.").arg(layer.name);
			continue;
		}
		const QByteArray data = files.value(layer.suffix);
		const QList<QPointF> drawn = points(data, GerberUnits);
		if (!data.contains("%MOIN*%") || !data.contains("%FSLAX26Y26*%") || !data.trimmed().endsWith("M02*")) {
			problems << tr("The %1 file is not complete.").arg(layer.name);
			continue;
		}
		if (drawn.isEmpty()) {
			if (layer.needed) problems << tr("The %1 file is empty.").arg(layer.name);
			continue;
		}
		const bool isCopper = layer.suffix == GerberGenerator::CopperTopSuffix || layer.suffix == GerberGenerator::CopperBottomSuffix;
		if (isCopper && !std::all_of(drawn.begin(), drawn.end(), [&room](const QPointF & point) { return room.contains(point); })) {
			problems << tr("The %1 file has copper outside the board.").arg(layer.name);
		}
		found << layer.name;
	}

	if (!outline.isEmpty() && (std::abs(outline.width() - expected.size.width()) > SizeTolerance || std::abs(outline.height() - expected.size.height()) > SizeTolerance)) {
		problems << tr("The outline file is %1 by %2 millimeters, but the board is %3 by %4.")
					.arg(mm(outline.width()), mm(outline.height()), mm(expected.size.width()), mm(expected.size.height()));
	}

	const QByteArray drill = files.value(GerberGenerator::DrillSuffix);
	const QList<QPointF> holes = points(drill, DrillUnits);
	if (drill.isEmpty()) {
		if (!expected.holes.isEmpty()) problems << tr("The drill file is missing.");
	}
	else if (!drill.contains("M48") || !drill.contains("INCH") || !drill.trimmed().endsWith("M30")) {
		problems << tr("The drill file is not complete.");
	}
	else {
		found << tr("drill holes");
	}
	int missing = 0;
	Q_FOREACH (const QPointF & pin, expected.holes) {
		if (!std::any_of(holes.begin(), holes.end(), [&pin](const QPointF & hole) { return std::hypot(hole.x() - pin.x(), hole.y() - pin.y()) < HoleTolerance; })) missing++;
	}
	if (missing > 0 && !drill.isEmpty()) problems << tr("%1 of the %2 pins that go through the board have no hole in the drill file.").arg(missing).arg(expected.holes.count());

	static const QRegularExpression drillSize("T\\d+C([\\d.]+)");
	QSet<QString> sizes;
	auto matches = drillSize.globalMatch(QString::fromLatin1(drill));
	while (matches.hasNext()) sizes.insert(mm(matches.next().captured(1).toDouble()));
	QStringList sorted = sizes.values();
	std::sort(sorted.begin(), sorted.end(), [](const QString & a, const QString & b) { return a.toDouble() < b.toDouble(); });

	QStringList lines;
	lines << tr("Copper layers: %1").arg(expected.twoLayers ? 2 : 1);
	lines << tr("Size: %1 by %2 millimeters").arg(mm(outline.width()), mm(outline.height()));
	lines << tr("Holes: %1").arg(holes.count());
	if (!sorted.isEmpty()) lines << tr("Hole sizes in millimeters: %1").arg(sorted.join(", "));
	lines << tr("Files: %1").arg(found.join(", "));
	summary = lines.join("\n");
	return problems;
}

static BoardFiles::Expected expectedFrom(PCBSketchWidget * pcb, ItemBase * board, const QList<ItemBase *> & parts)
{
	const QRectF rect = board->sceneBoundingRect();
	BoardFiles::Expected result;
	result.twoLayers = pcb->boardLayers() == 2;
	result.size = rect.size() / GraphicsUtils::SVGDPI;
	Q_FOREACH (ItemBase * part, parts) {
		Q_FOREACH (ConnectorItem * pin, BreadboardGridModel::pinsInOrder(part)) {
			if (pin->getCrossLayerConnectorItem() == nullptr) continue;		// it sits on one side
			const QPointF center = pin->sceneBoundingRect().center();
			result.holes.append(QPointF(center.x() - rect.left(), rect.bottom() - center.y()) / GraphicsUtils::SVGDPI);
		}
	}
	return result;
}

QStringList BoardFiles::save(PCBSketchWidget * pcb, ItemBase * board, const QList<ItemBase *> & parts, const QString & zipPath, QString & summary)
{
	const QStringList notSaved { tr("The files could not be written.") };
	QTemporaryDir made, readBack;
	if (!made.isValid() || !readBack.isValid()) return notSaved;

	// some board makers only take plain letters in file names
	QString name = QFileInfo(zipPath).completeBaseName();
	name.replace(QRegularExpression("[^A-Za-z0-9-]+"), "_");
	if (name.isEmpty() || name == "_") name = "board";

	QStringList problems;
	GerberGenerator::exportToGerber(name, made.path(), board, pcb, false, &problems);
	if (!problems.isEmpty()) return problems;

	// check what is in the zip itself, before it goes where the user asked
	const QString zip = readBack.filePath("board.zip"), unpacked = readBack.filePath("files");
	QString error;
	if (!QDir().mkpath(unpacked) || !FolderUtils::createZipAndSaveTo(QDir(made.path()), zip, { GerberGenerator::PickAndPlaceSuffix })) return notSaved;
	if (!FolderUtils::unzipTo(zip, unpacked, error)) return { tr("The zip file could not be read back: %1").arg(error) };

	QHash<QString, QByteArray> files;
	Q_FOREACH (const QFileInfo & info, QDir(unpacked).entryInfoList(QDir::Files)) {
		QFile file(info.filePath());
		if (!file.open(QIODevice::ReadOnly)) return notSaved;
		files.insert(info.fileName().mid(name.length()), file.readAll());
	}
	problems = check(files, expectedFrom(pcb, board, parts), summary);
	if (!problems.isEmpty()) return problems;

	QFile source(zip);
	QSaveFile target(zipPath);
	if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly)) return { tr("The zip file could not be saved: %1").arg(target.errorString()) };
	const QByteArray data = source.readAll();
	if (target.write(data) != data.size() || !target.commit()) return { tr("The zip file could not be saved: %1").arg(target.errorString()) };
	return {};
}
