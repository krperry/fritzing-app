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

#ifndef BREADBOARDLAYOUT_H
#define BREADBOARDLAYOUT_H

#include <QCoreApplication>
#include <QList>
#include <QPointF>
#include <QString>
#include <QVector>

/**
 * Works out the rows and columns of a breadboard from the positions of its
 * holes. Hole names are only used for the row letter, because the numbers in
 * them do not match the physical column on every breadboard.
 */
class BreadboardLayout
{
	Q_DECLARE_TR_FUNCTIONS(BreadboardLayout)

public:
	struct Hole {
		QString name;
		QPointF pos;
		QString bus;
	};

	enum class Sign { None, Minus, Plus };		// blue and red lines beside the rails
	enum class Section { UpperRails, UpperHalf, LowerHalf, LowerRails, Main };

	struct Row {
		QString letter;
		bool rail = false;
		Section section = Section::Main;
		Sign sign = Sign::None;
		QVector<int> holes;		// index into the hole list by column, -1 where there is no hole
	};

	void build(const QList<Hole> & holes);

	// For drawings with a blue line above and a red line below each pair of
	// rails. Goes by position, as boards differ in which letter is on top.
	void markRails();

	int rowCount() const { return m_rows.count(); }
	int columnCount() const { return m_columnCount; }
	const Row & row(int row) const { return m_rows.at(row); }
	int holeAt(int row, int column) const;

	QString rowName(int row) const;
	QString holeName(int row, int column) const;
	QString sectionName(int row) const;

	// accepts E12, 12E, "e 12"; returns false if there is no such row or column
	bool parseHoleName(const QString & text, int & row, int & column) const;

	int nextSectionRow(int row, int direction) const;

	static QString rowLetter(const QString & holeName);

protected:
	QVector<Row> m_rows;
	int m_columnCount = 0;
};

#endif
