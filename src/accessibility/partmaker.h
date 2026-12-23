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

#ifndef PARTMAKER_H
#define PARTMAKER_H

#include <QCoreApplication>
#include <QStringList>

/**
 * Makes a new part from its measurements, for people who cannot draw one. It
 * makes simple parts with legs that go through the board, in one or two rows.
 * All lengths are in millimeters.
 */
class PartMaker
{
	Q_DECLARE_TR_FUNCTIONS(PartMaker)

public:
	enum Shape { Round, OneRow, TwoRows };
	enum Field { NoField, TitleField, PinsField, SpacingField, RowField, LegField };

	QString title;
	QString description;
	QString tags;			// separated by commas
	QString label;			// such as Q, for Q1
	QString author;
	Shape shape = Round;
	QStringList pins;		// "name" or "name: how to find it"
	double spacing = 2.54;
	double rowSpacing = 7.62;
	double leg = 0.6;		// the widest measurement across a leg
	double length = 5;		// along the row of legs, or the diameter
	double width = 5;

	// what has to be put right first; field is where
	QString problem(Field & field) const;
	QStringList warnings() const;
	// everything that will be made, in words
	QString report() const;
	// writes a .fzpz file; returns what went wrong
	QString save(const QString & path) const;

	double hole() const;
	double ring() const;

protected:
	struct Point { double x, y; };

	QString pinName(int pin) const;
	QString pinNote(int pin) const;
	int perRow() const;
	Point place(int pin, double step, double rows) const;		// from the middle of the part
	double breadboardStep() const;
	double breadboardRows() const;
	QString partFile(const QString & id) const;
	QString breadboardSvg(const QString & layer) const;
	QString schematicSvg() const;
	QString pcbSvg() const;
};

#endif
