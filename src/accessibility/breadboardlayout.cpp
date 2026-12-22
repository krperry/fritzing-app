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

#include "breadboardlayout.h"

#include <QHash>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>

namespace {

// Holes closer together than this, in scene units, are in the same row or
// column. Holes are normally 9 units apart.
constexpr double Tolerance = 2.0;
constexpr int MinHolesOnRailBus = 3;
constexpr double GapFactor = 1.5;

QVector<double> cluster(QVector<double> values)
{
	std::sort(values.begin(), values.end());
	QVector<double> result;
	double last = 0;
	for (double value : values) {
		if (result.isEmpty() || value - last > Tolerance) {
			result.append(value);
		}
		last = value;
	}
	return result;
}

int nearest(const QVector<double> & values, double value)
{
	int best = 0;
	for (int i = 1; i < values.count(); i++) {
		if (std::abs(values.at(i) - value) < std::abs(values.at(best) - value)) best = i;
	}
	return best;
}

double typicalStep(const QVector<double> & values)
{
	QVector<double> steps;
	for (int i = 1; i < values.count(); i++) {
		steps.append(values.at(i) - values.at(i - 1));
	}
	if (steps.isEmpty()) return 1;
	std::sort(steps.begin(), steps.end());
	return steps.at(steps.count() / 2);
}

}

QString BreadboardLayout::rowLetter(const QString & holeName)
{
	static const QRegularExpression pattern("^(?:pin)?(?:\\d+([A-Za-z])|([A-Za-z])\\d+)$");
	const QRegularExpressionMatch match = pattern.match(holeName.trimmed());
	if (!match.hasMatch()) return QString();
	return (match.captured(1) + match.captured(2)).toUpper();
}

void BreadboardLayout::build(const QList<Hole> & holes)
{
	m_rows.clear();
	m_columnCount = 0;
	if (holes.isEmpty()) return;

	QVector<double> ys;
	for (const Hole & hole : holes) ys.append(hole.pos.y());
	const QVector<double> rows = cluster(ys);
	const double rowStep = typicalStep(rows);
	m_rows.resize(rows.count());

	QVector<int> rowOf(holes.count());
	QVector<QVector<double>> rowXs(rows.count());
	QVector<QHash<QString, int>> letters(rows.count());
	QVector<QHash<QString, int>> buses(rows.count());
	for (int i = 0; i < holes.count(); i++) {
		const Hole & hole = holes.at(i);
		const int r = nearest(rows, hole.pos.y());
		rowOf[i] = r;
		rowXs[r].append(hole.pos.x());
		const QString letter = rowLetter(hole.name);
		if (!letter.isEmpty()) letters[r][letter]++;
		if (!hole.bus.isEmpty()) buses[r][hole.bus]++;
	}
	for (int r = 0; r < rows.count(); r++) {
		for (int count : buses.at(r)) {
			if (count >= MinHolesOnRailBus) m_rows[r].rail = true;
		}
	}

	// Count columns from the main holes. On some breadboards the rails are
	// drawn a fraction of a column to one side.
	QVector<double> mainXs, allXs;
	for (int r = 0; r < rows.count(); r++) {
		allXs += rowXs.at(r);
		if (!m_rows.at(r).rail) mainXs += rowXs.at(r);
	}
	const QVector<double> columns = cluster(mainXs.isEmpty() ? allXs : mainXs);
	const double columnStep = typicalStep(columns);

	QVector<int> columnOf(holes.count());
	int first = 0, last = 0;
	for (int i = 0; i < holes.count(); i++) {
		columnOf[i] = qRound((holes.at(i).pos.x() - columns.first()) / columnStep);
		first = qMin(first, columnOf.at(i));
		last = qMax(last, columnOf.at(i));
	}
	m_columnCount = last - first + 1;
	for (Row & row : m_rows) row.holes.fill(-1, m_columnCount);
	for (int i = 0; i < holes.count(); i++) {
		m_rows[rowOf.at(i)].holes[columnOf.at(i) - first] = i;
	}

	int mainBlocks = 0;
	QVector<int> block(rows.count(), -1);
	for (int r = 0; r < rows.count(); r++) {
		Row & row = m_rows[r];
		int most = 0;
		for (auto it = letters.at(r).constBegin(); it != letters.at(r).constEnd(); ++it) {
			if (it.value() > most) {
				most = it.value();
				row.letter = it.key();
			}
		}
		if (row.letter.isEmpty()) row.letter = QString::number(r + 1);
		if (row.rail) continue;
		const bool startsBlock = (r == 0) || m_rows.at(r - 1).rail || (rows.at(r) - rows.at(r - 1) > rowStep * GapFactor);
		if (startsBlock) mainBlocks++;
		block[r] = mainBlocks - 1;
	}

	bool seenMain = false;
	for (int r = 0; r < rows.count(); r++) {
		Row & row = m_rows[r];
		if (row.rail) {
			row.section = seenMain ? Section::LowerRails : Section::UpperRails;
			continue;
		}
		seenMain = true;
		if (mainBlocks != 2) row.section = Section::Main;
		else row.section = (block.at(r) == 0) ? Section::UpperHalf : Section::LowerHalf;
	}
}

int BreadboardLayout::holeAt(int row, int column) const
{
	if (row < 0 || row >= m_rows.count() || column < 0 || column >= m_columnCount) return -1;
	return m_rows.at(row).holes.at(column);
}

QString BreadboardLayout::rowName(int row) const
{
	const Row & r = m_rows.at(row);
	return r.rail ? tr("Rail %1").arg(r.letter) : r.letter;
}

void BreadboardLayout::markRails()
{
	for (const Section section : {Section::UpperRails, Section::LowerRails}) {
		QList<int> rails;
		for (int r = 0; r < m_rows.count(); r++) {
			if (m_rows.at(r).rail && m_rows.at(r).section == section) rails.append(r);
		}
		if (rails.count() != 2) continue;
		m_rows[rails.first()].sign = Sign::Minus;
		m_rows[rails.last()].sign = Sign::Plus;
	}
}

QString BreadboardLayout::holeName(int row, int column) const
{
	const Row & r = m_rows.at(row);
	if (r.rail) return tr("Rail %1 %2", "power rail letter, column").arg(r.letter).arg(column + 1);
	return QString("%1%2").arg(r.letter).arg(column + 1);
}

QString BreadboardLayout::sectionName(int row) const
{
	switch (m_rows.at(row).section) {
	case Section::UpperRails: return tr("Upper rails");
	case Section::UpperHalf: return tr("Upper half");
	case Section::LowerHalf: return tr("Lower half");
	case Section::LowerRails: return tr("Lower rails");
	case Section::Main: break;
	}
	return tr("Main area");
}

bool BreadboardLayout::parseHoleName(const QString & text, int & row, int & column) const
{
	static const QRegularExpression pattern("^(?:([A-Za-z])\\s*(\\d+)|(\\d+)\\s*([A-Za-z]))$");
	const QRegularExpressionMatch match = pattern.match(text.trimmed());
	if (!match.hasMatch()) return false;

	const QString letter = (match.captured(1) + match.captured(4)).toUpper();
	const int number = (match.captured(2) + match.captured(3)).toInt();
	if (number < 1 || number > m_columnCount) return false;

	for (int r = 0; r < m_rows.count(); r++) {
		if (m_rows.at(r).letter == letter) {
			row = r;
			column = number - 1;
			return true;
		}
	}
	return false;
}

int BreadboardLayout::nextSectionRow(int row, int direction) const
{
	if (m_rows.isEmpty()) return -1;
	int r = row;
	const Section start = m_rows.at(row).section;
	while (r >= 0 && r < m_rows.count() && m_rows.at(r).section == start) r += direction;
	if (r < 0 || r >= m_rows.count()) return row;
	// land on the first row of the section, whichever way we came from
	const Section target = m_rows.at(r).section;
	while (r > 0 && m_rows.at(r - 1).section == target) r--;
	return r;
}
