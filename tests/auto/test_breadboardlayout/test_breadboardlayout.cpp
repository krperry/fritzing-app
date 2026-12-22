#define BOOST_TEST_MODULE BreadboardLayout_Tests
#include <boost/test/included/unit_test.hpp>

#include "accessibility/breadboardlayout.h"

using Section = BreadboardLayout::Section;

// The default breadboard: 63 columns, and rails from column 3 to 61 with
// every sixth hole missing.
static QList<BreadboardLayout::Hole> defaultBoard()
{
	QList<BreadboardLayout::Hole> holes;
	const QList<QPair<QString, double>> rails { {"Z", 0}, {"Y", 9}, {"X", 162}, {"W", 171} };
	for (const auto & rail : rails) {
		for (int c = 3; c <= 61; c++) {
			if ((c - 2) % 6 == 0) continue;
			holes.append({QString("pin%1%2").arg(c).arg(rail.first), QPointF((c - 1) * 9.0, rail.second), "bus" + rail.first});
		}
	}
	const QString letters("JIHGFEDCBA");
	for (int r = 0; r < 10; r++) {
		const double y = 36 + (r * 9) + (r >= 5 ? 18 : 0);
		for (int c = 1; c <= 63; c++) {
			holes.append({QString("pin%1%2").arg(c).arg(letters.at(r)), QPointF((c - 1) * 9.0, y), QString("bus%1%2").arg(c).arg(r < 5 ? "F-J" : "A-E")});
		}
	}
	return holes;
}

BOOST_AUTO_TEST_CASE( rows_match_the_drawing )
{
	BreadboardLayout layout;
	layout.build(defaultBoard());
	BOOST_REQUIRE_EQUAL(layout.rowCount(), 14);
	BOOST_CHECK_EQUAL(layout.columnCount(), 63);

	QString order;
	for (int r = 0; r < layout.rowCount(); r++) order += layout.row(r).letter;
	BOOST_CHECK_EQUAL(order.toStdString(), "ZYJIHGFEDCBAXW");

	BOOST_CHECK(layout.row(0).rail);
	BOOST_CHECK(layout.row(0).section == Section::UpperRails);
	BOOST_CHECK(!layout.row(2).rail);
	BOOST_CHECK(layout.row(6).section == Section::UpperHalf);
	BOOST_CHECK(layout.row(7).section == Section::LowerHalf);
	BOOST_CHECK(layout.row(13).section == Section::LowerRails);
}

BOOST_AUTO_TEST_CASE( holes_and_missing_rail_holes )
{
	const auto holes = defaultBoard();
	BreadboardLayout layout;
	layout.build(holes);

	int found = 0;
	for (int r = 0; r < layout.rowCount(); r++) {
		for (int c = 0; c < layout.columnCount(); c++) {
			const int i = layout.holeAt(r, c);
			if (i < 0) continue;
			found++;
			BOOST_CHECK_EQUAL(holes.at(i).name.toStdString(), QString("pin%1%2").arg(c + 1).arg(layout.row(r).letter).toStdString());
		}
	}
	BOOST_CHECK_EQUAL(found, 830);
	BOOST_CHECK_EQUAL(layout.holeAt(0, 13), -1);	// rail Z, column 14
	BOOST_CHECK_EQUAL(layout.holeAt(0, 0), -1);
	BOOST_CHECK_EQUAL(layout.holeAt(-1, 0), -1);
	BOOST_CHECK_EQUAL(layout.holeAt(0, 63), -1);
}

BOOST_AUTO_TEST_CASE( names_and_go_to )
{
	BreadboardLayout layout;
	layout.build(defaultBoard());
	int row = -1, column = -1;
	for (const QString & text : {"E12", "e12", " 12e ", "E 12"}) {
		BOOST_REQUIRE(layout.parseHoleName(text, row, column));
		BOOST_CHECK_EQUAL(layout.holeName(row, column).toStdString(), "E12");
	}
	BOOST_REQUIRE(layout.parseHoleName("z16", row, column));
	BOOST_CHECK_EQUAL(layout.holeName(row, column).toStdString(), "Rail Z 16");
	for (const QString & text : {"", "E", "12", "E0", "E64", "Q5", "hello"}) {
		BOOST_CHECK(!layout.parseHoleName(text, row, column));
	}
}

BOOST_AUTO_TEST_CASE( sections )
{
	BreadboardLayout layout;
	layout.build(defaultBoard());
	BOOST_CHECK_EQUAL(layout.nextSectionRow(1, 1), 2);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(4, 1), 7);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(9, 1), 12);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(9, -1), 2);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(0, -1), 0);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(13, 1), 13);
}

// older breadboards start their numbering at 98, so names cannot give the column
BOOST_AUTO_TEST_CASE( column_comes_from_position )
{
	QList<BreadboardLayout::Hole> holes;
	const QStringList numbers { "98", "0", "1", "2" };
	for (int c = 0; c < numbers.count(); c++) {
		for (int r = 0; r < 5; r++) {
			holes.append({QString(QChar('A' + r)) + numbers.at(c), QPointF(c * 9.0, r * 9.0), "bus" + numbers.at(c)});
		}
	}
	BreadboardLayout layout;
	layout.build(holes);
	BOOST_CHECK_EQUAL(layout.columnCount(), 4);
	BOOST_CHECK_EQUAL(layout.holeName(0, 0).toStdString(), "A1");
	BOOST_CHECK_EQUAL(holes.at(layout.holeAt(0, 2)).name.toStdString(), "A1");
	BOOST_CHECK(layout.row(0).section == Section::Main);
}

// the half breadboard draws its rails about a third of a column to the right
BOOST_AUTO_TEST_CASE( offset_rails_do_not_add_columns )
{
	QList<BreadboardLayout::Hole> holes;
	for (int c = 0; c < 30; c++) {
		if (c < 29 && c % 6 != 5) holes.append({QString("pin%1Z").arg(c + 3), QPointF(16.4 + (c * 9.0), 9), "busZ"});
		for (int r = 0; r < 5; r++) {
			holes.append({QString("pin%1%2").arg(c + 1).arg(QChar('A' + r)), QPointF(13.1 + (c * 9.0), 45 + (r * 9.0)), QString("bus%1").arg(c)});
		}
	}
	BreadboardLayout layout;
	layout.build(holes);
	BOOST_CHECK_EQUAL(layout.columnCount(), 30);
	int found = 0;
	for (int c = 0; c < 30; c++) {
		found += (layout.holeAt(0, c) >= 0) ? 1 : 0;
		for (int r = 1; r < 6; r++) BOOST_CHECK(layout.holeAt(r, c) >= 0);
	}
	BOOST_CHECK_EQUAL(found, 25);
}

BOOST_AUTO_TEST_CASE( marked_rails )
{
	using Sign = BreadboardLayout::Sign;
	BreadboardLayout layout;
	layout.build(defaultBoard());
	for (int r = 0; r < layout.rowCount(); r++) BOOST_CHECK(layout.row(r).sign == Sign::None);
	layout.markRails();
	BOOST_CHECK(layout.row(0).sign == Sign::Minus);
	BOOST_CHECK(layout.row(1).sign == Sign::Plus);
	BOOST_CHECK(layout.row(2).sign == Sign::None);
	BOOST_CHECK(layout.row(12).sign == Sign::Minus);
	BOOST_CHECK(layout.row(13).sign == Sign::Plus);
	BOOST_CHECK_EQUAL(layout.holeName(1, 2).toStdString(), "Rail Y 3");
}

BOOST_AUTO_TEST_CASE( empty_board )
{
	BreadboardLayout layout;
	layout.build({});
	BOOST_CHECK_EQUAL(layout.rowCount(), 0);
	BOOST_CHECK_EQUAL(layout.columnCount(), 0);
	BOOST_CHECK_EQUAL(layout.nextSectionRow(0, 1), -1);
}
