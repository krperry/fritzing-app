#define BOOST_TEST_MODULE BoardArranger_Tests
#include <boost/test/included/unit_test.hpp>

#include "accessibility/boardarranger.h"

#include <cmath>

using Part = BoardArranger::Part;
using Pin = BoardArranger::Pin;

static Part twoPins(double width, double height, double apart, int net1, int net2)
{
	Part part;
	part.size = QSizeF(width, height);
	part.pins = { Pin{QPointF(-apart / 2, 0), net1}, Pin{QPointF(apart / 2, 0), net2} };
	return part;
}

// The light detector: a 555 timer, sensor, resistors, capacitors, piezo,
// button and coin cell holder.
static BoardArranger lightDetector()
{
	enum { Plus, Ground, Timing, Discharge, Sensor, Output, Piezo, Control, Battery };
	BoardArranger board;
	Part timer;
	timer.size = QSizeF(10.7, 10.7);
	const int nets[8] = { Ground, Timing, Output, Plus, Control, Timing, Discharge, Plus };
	for (int i = 0; i < 8; i++) {
		const double x = (i < 4 ? i : 7 - i) * 2.54 - 3.81;
		timer.pins.append(Pin{QPointF(x, i < 4 ? 3.81 : -3.81), nets[i]});
	}
	Part button;
	button.size = QSizeF(8.2, 6.5);
	button.pins = { Pin{QPointF(3.25, 2.25), Battery}, Pin{QPointF(-3.25, 2.25), Battery}, Pin{QPointF(3.25, -2.25), Plus}, Pin{QPointF(-3.25, -2.25), Plus} };
	board.parts = {
		timer, button,
		twoPins(24, 21.7, 20, Ground, Battery),
		twoPins(12, 12, 6.5, Ground, Piezo),
		twoPins(4.6, 4, 2.54, Sensor, Discharge),
		twoPins(12.1, 2.2, 10.16, Plus, Discharge), twoPins(12.1, 2.2, 10.16, Discharge, Timing),
		twoPins(12.1, 2.2, 10.16, Plus, Sensor), twoPins(12.1, 2.2, 10.16, Output, Piezo),
		twoPins(4.6, 2, 2.54, Timing, Ground), twoPins(4.6, 2, 2.54, Plus, Ground), twoPins(4.6, 2, 2.54, Control, Ground),
		twoPins(5.3, 5.3, 2.54, Plus, Ground)
	};
	return board;
}

BOOST_AUTO_TEST_CASE( quarter_turns_go_clockwise )
{
	// y goes down, so right turns to down
	BOOST_CHECK(BoardArranger::turned(QPointF(1, 0), 1) == QPointF(0, 1));
	BOOST_CHECK(BoardArranger::turned(QPointF(1, 2), 2) == QPointF(-1, -2));
	BOOST_CHECK(BoardArranger::turned(QPointF(1, 2), 4) == QPointF(1, 2));
	BOOST_CHECK(BoardArranger::turned(QPointF(1, 0), -1) == QPointF(0, -1));
}

BOOST_AUTO_TEST_CASE( measures_a_layout )
{
	BoardArranger board;
	board.gap = 2;
	board.parts = { twoPins(4, 2, 2, 0, 1), twoPins(4, 2, 2, 0, 1) };
	board.parts[0].center = QPointF(4, 3);
	board.parts[1].center = QPointF(4, 7);
	BOOST_CHECK_CLOSE(board.connectionLength(), 8.0, 0.001);
	BOOST_CHECK_EQUAL(board.crossings(), 0);
	BOOST_CHECK(!board.hasOverlaps());
	BOOST_CHECK_CLOSE(board.boardSize().width(), 8.0, 0.001);
	BOOST_CHECK_CLOSE(board.boardSize().height(), 10.0, 0.001);

	board.parts[1].turns = 2;		// now the two connections cross
	BOOST_CHECK_EQUAL(board.crossings(), 1);
	board.parts[1].center = QPointF(4, 6.5);
	BOOST_CHECK(board.hasOverlaps());
}

BOOST_AUTO_TEST_CASE( light_detector_gets_small )
{
	for (unsigned seed = 1; seed <= 3; seed++) {
		BoardArranger board = lightDetector();
		BOOST_REQUIRE(board.arrange(seed));
		BOOST_CHECK(!board.hasOverlaps());
		const QSizeF size = board.boardSize();
		BOOST_TEST_MESSAGE("light detector " << size.width() << " x " << size.height() << ", connections " << board.connectionLength() << ", crossings " << board.crossings());
		BOOST_CHECK_LT(size.width() * size.height(), 2200);
		BOOST_CHECK_LE(board.crossings(), 4);
	}
}

BOOST_AUTO_TEST_CASE( same_seed_gives_the_same_layout )
{
	BoardArranger a = lightDetector(), b = lightDetector();
	BOOST_REQUIRE(a.arrange(5));
	BOOST_REQUIRE(b.arrange(5));
	for (int i = 0; i < a.parts.count(); i++) {
		BOOST_CHECK(a.parts.at(i).center == b.parts.at(i).center);
		BOOST_CHECK_EQUAL(a.parts.at(i).turns, b.parts.at(i).turns);
	}
}

BOOST_AUTO_TEST_CASE( leaves_fixed_parts_and_directions_alone )
{
	BoardArranger board = lightDetector();
	board.parts[2].fixed = true;
	board.parts[2].center = QPointF(14, 40);
	board.parts[2].turns = 1;
	board.parts[0].turnable = false;
	BOOST_REQUIRE(board.arrange());
	BOOST_CHECK(board.parts.at(2).center == QPointF(14, 40));
	BOOST_CHECK_EQUAL(board.parts.at(2).turns, 1);
	BOOST_CHECK_EQUAL(board.parts.at(0).turns, 0);
	BOOST_CHECK(!board.hasOverlaps());
}

BOOST_AUTO_TEST_CASE( respects_the_largest_board )
{
	BoardArranger board = lightDetector();
	board.largest = QSizeF(80, 30);
	BOOST_REQUIRE(board.arrange());
	BOOST_CHECK_LE(board.boardSize().height(), 30.01);

	board = lightDetector();
	board.largest = QSizeF(25, 25);
	const QPointF before = board.parts.at(0).center;
	BOOST_CHECK(!board.arrange());
	BOOST_CHECK(board.parts.at(0).center == before);
}

BOOST_AUTO_TEST_CASE( unusual_boards )
{
	BoardArranger empty;
	BOOST_CHECK(empty.arrange());

	BoardArranger one;
	one.parts = { twoPins(4, 2, 2, 0, 1) };
	BOOST_REQUIRE(one.arrange());
	BOOST_CHECK_LT(one.boardSize().width() * one.boardSize().height(), 60);

	BoardArranger big;
	for (int i = 0; i < 60; i++) big.parts.append(twoPins(10, 3, 7.62, i / 2, 30 + i / 3));
	BOOST_REQUIRE(big.arrange());
	BOOST_CHECK(!big.hasOverlaps());
}

BOOST_AUTO_TEST_CASE( parts_go_to_the_edge )
{
	for (unsigned seed = 1; seed <= 3; seed++) {
		BoardArranger board = lightDetector();
		board.parts[4].atEdge = true;		// the sensor
		board.parts[1].atEdge = true;
		BOOST_REQUIRE(board.arrange(seed));
		BOOST_CHECK(!board.hasOverlaps());
		BOOST_CHECK(board.sideOf(4) != BoardArranger::NoSide);
		BOOST_CHECK(board.sideOf(1) != BoardArranger::NoSide);
		BOOST_CHECK_LT(board.boardSize().width() * board.boardSize().height(), 2500);
	}

	// next to a part that cannot move, on a board of a known size
	BoardArranger board = lightDetector();
	board.largest = QSizeF(80, 60);
	board.parts[2].fixed = true;
	board.parts[2].center = QPointF(40, 30);
	board.parts[4].atEdge = true;
	BOOST_REQUIRE(board.arrange());
	BOOST_CHECK(!board.hasOverlaps());
	BOOST_CHECK(board.sideOf(4) != BoardArranger::NoSide);
}
