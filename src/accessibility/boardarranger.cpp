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

#include "boardarranger.h"

#include <QHash>

#include <algorithm>
#include <cmath>
#include <future>
#include <random>
#include <vector>

// How much each thing counts, compared with one millimeter of connection.
static constexpr double CrossingCost = 8;
static constexpr double AreaCost = 0.15;		// a square millimeter of board
static constexpr double UnevenCost = 0.5;		// a millimeter longer than wide
static constexpr double OverlapCost = 40;
static constexpr double OutsideCost = 200;
static constexpr double EdgeCost = 8;		// a millimeter away from an edge

static constexpr int Tries = 8;
static constexpr double Tiny = 0.001;
static constexpr double NearEdge = 4;		// millimeters that a part can be moved at the end

namespace {

struct Box { double x, y, w, h; };		// middle and half sizes, with room around it
struct Line { double x1, y1, x2, y2; int net; };

/** One attempt, on plain arrays because it is scored very many times. */
class Attempt
{
public:
	Attempt(const BoardArranger & board, unsigned int seed);

	void run();
	double score(double overlapCost);
	bool fits();

	QList<BoardArranger::Part> parts;

protected:
	void place(int part);
	void joinNets();
	double overlap() const;
	double outside() const;
	BoardArranger::Side nearestSide(size_t part, const QSizeF & board, double & distance) const;
	double offEdge() const;
	QSizeF edges() const;
	void moveToSides(const QSizeF & board, const QList<BoardArranger::Side> & sides);
	QSizeF extent() const;
	double between(double low, double high) { return std::uniform_real_distribution<double>(low, high)(m_random); }

	double m_gap;
	QSizeF m_largest;
	std::mt19937 m_random;
	std::vector<Box> m_boxes;
	std::vector<std::vector<std::pair<int, int>>> m_nets;		// part, pin
	std::vector<std::vector<QPointF>> m_pins;
	std::vector<Line> m_lines;
	std::vector<int> m_movable;
	bool m_anyFixed = false;
	bool m_anyAtEdge = false;
	double m_length = 0;

	friend class ::BoardArranger;
};

bool cross(const Line & a, const Line & b)
{
	auto side = [](const Line & line, double x, double y) { return (line.x2 - line.x1) * (y - line.y1) - (line.y2 - line.y1) * (x - line.x1); };
	return side(a, b.x1, b.y1) * side(a, b.x2, b.y2) < 0 && side(b, a.x1, a.y1) * side(b, a.x2, a.y2) < 0;
}

int countCrossings(const std::vector<Line> & lines)
{
	int result = 0;
	for (size_t i = 0; i < lines.size(); i++) {
		for (size_t j = i + 1; j < lines.size(); j++) {
			if (lines[i].net != lines[j].net && cross(lines[i], lines[j])) result++;
		}
	}
	return result;
}

Attempt::Attempt(const BoardArranger & board, unsigned int seed) : parts(board.parts), m_gap(board.gap), m_largest(board.largest), m_random(seed)
{
	QHash<int, int> index;
	for (int p = 0; p < parts.count(); p++) {
		for (int i = 0; i < parts.at(p).pins.count(); i++) {
			const int net = parts.at(p).pins.at(i).net;
			if (net < 0) continue;
			if (!index.contains(net)) {
				index.insert(net, int(m_nets.size()));
				m_nets.emplace_back();
			}
			m_nets[index.value(net)].push_back({p, i});
		}
		if (!parts.at(p).fixed) m_movable.push_back(p);
		m_anyFixed = m_anyFixed || parts.at(p).fixed;
		m_anyAtEdge = m_anyAtEdge || (parts.at(p).atEdge && !parts.at(p).fixed);
	}
	m_boxes.resize(parts.count());
	m_pins.resize(parts.count());
	for (int p = 0; p < parts.count(); p++) {
		m_pins[p].resize(parts.at(p).pins.count());
		place(p);
	}
}

void Attempt::place(int p)
{
	const BoardArranger::Part & part = parts.at(p);
	const bool sideways = part.turns % 2 != 0;
	const double w = (sideways ? part.size.height() : part.size.width()) + m_gap;
	const double h = (sideways ? part.size.width() : part.size.height()) + m_gap;
	m_boxes[p] = { part.center.x(), part.center.y(), w / 2, h / 2 };
	for (int i = 0; i < part.pins.count(); i++) m_pins[p][i] = part.center + BoardArranger::turned(part.pins.at(i).pos, part.turns);
}

void Attempt::joinNets()
{
	// the shortest set of lines that joins each net (Prim)
	m_lines.clear();
	m_length = 0;
	std::vector<double> best;
	std::vector<int> from;
	for (size_t n = 0; n < m_nets.size(); n++) {
		const auto & net = m_nets[n];
		best.assign(net.size(), 1e18);
		from.assign(net.size(), 0);
		auto pos = [&](size_t i) { return m_pins[net[i].first][net[i].second]; };
		size_t last = 0;
		best[0] = -1;
		for (size_t added = 1; added < net.size(); added++) {
			size_t next = 0;
			for (size_t i = 0; i < net.size(); i++) {
				if (best[i] < 0) continue;
				const QPointF d = pos(i) - pos(last);
				const double length = d.x() * d.x() + d.y() * d.y();
				if (length < best[i]) {
					best[i] = length;
					from[i] = int(last);
				}
				if (next == 0 || best[i] < best[next]) next = i;
			}
			const QPointF a = pos(next), b = pos(from[next]);
			m_length += std::sqrt(best[next]);
			m_lines.push_back({ a.x(), a.y(), b.x(), b.y(), int(n) });
			best[next] = -1;
			last = next;
		}
	}
}

double Attempt::overlap() const
{
	double result = 0;
	for (size_t i = 0; i < m_boxes.size(); i++) {
		for (size_t j = i + 1; j < m_boxes.size(); j++) {
			const Box & a = m_boxes[i], & b = m_boxes[j];
			const double w = a.w + b.w - std::abs(a.x - b.x);
			if (w <= Tiny) continue;
			const double h = a.h + b.h - std::abs(a.y - b.y);
			if (h <= Tiny) continue;
			if (parts.at(int(i)).fixed && parts.at(int(j)).fixed) continue;
			result += std::min(w, h) + w * h * 0.1;
		}
	}
	return result;
}

QSizeF Attempt::extent() const
{
	double w = 0, h = 0;
	for (const Box & box : m_boxes) {
		w = std::max(w, box.x + box.w);
		h = std::max(h, box.y + box.h);
	}
	return QSizeF(w + m_gap / 2, h + m_gap / 2);
}

BoardArranger::Side Attempt::nearestSide(size_t p, const QSizeF & board, double & distance) const
{
	const Box & box = m_boxes[p];
	const double room = m_gap / 2;
	const double from[4] = { box.x - box.w - room, board.width() - box.x - box.w - room, box.y - box.h - room, board.height() - box.y - box.h - room };		// in the order of Side
	const int side = int(std::min_element(from, from + 4) - from);
	distance = std::max(0.0, from[side]);
	return BoardArranger::Side(BoardArranger::Left + side);
}

QSizeF Attempt::edges() const
{
	// if every part can move, they can all be moved to the edges of a bigger board later
	return m_anyFixed && m_largest.isValid() ? m_largest : extent();
}

double Attempt::offEdge() const
{
	if (!m_anyAtEdge) return 0;
	const QSizeF board = edges();
	double result = 0;
	for (size_t i = 0; i < m_boxes.size(); i++) {
		const BoardArranger::Part & part = parts.at(int(i));
		if (!part.atEdge || part.fixed) continue;
		double distance;
		nearestSide(i, board, distance);
		result += distance;
	}
	return result;
}

void Attempt::moveToSides(const QSizeF & board, const QList<BoardArranger::Side> & sides)
{
	const double room = m_gap / 2;
	for (int i = 0; i < parts.count(); i++) {
		BoardArranger::Part & part = parts[i];
		if (!part.atEdge || part.fixed) continue;
		const Box & box = m_boxes[size_t(i)];
		if (sides.at(i) == BoardArranger::Left) part.center.setX(box.w + room);
		else if (sides.at(i) == BoardArranger::Right) part.center.setX(board.width() - box.w - room);
		else if (sides.at(i) == BoardArranger::Top) part.center.setY(box.h + room);
		else if (sides.at(i) == BoardArranger::Bottom) part.center.setY(board.height() - box.h - room);
		place(i);
	}
}

double Attempt::outside() const
{
	double result = 0;
	for (size_t i = 0; i < m_boxes.size(); i++) {
		if (parts.at(int(i)).fixed) continue;
		const Box & box = m_boxes[i];
		result += std::max(0.0, box.w + m_gap / 2 - box.x) + std::max(0.0, box.h + m_gap / 2 - box.y);
		if (m_largest.isValid()) result += std::max(0.0, box.x + box.w + m_gap / 2 - m_largest.width()) + std::max(0.0, box.y + box.h + m_gap / 2 - m_largest.height());
	}
	return result;
}

double Attempt::score(double overlapCost)
{
	joinNets();
	const QSizeF size = extent();
	return m_length + CrossingCost * countCrossings(m_lines) + AreaCost * size.width() * size.height()
		+ UnevenCost * std::abs(size.width() - size.height()) + overlapCost * overlap() + OutsideCost * outside() + EdgeCost * offEdge();
}

bool Attempt::fits()
{
	return overlap() < Tiny && outside() < Tiny;
}

void Attempt::run()
{
	if (m_movable.empty()) return;

	double area = 0;
	for (const Box & box : m_boxes) area += 4 * box.w * box.h;
	const double side = std::sqrt(area) * 1.4;
	for (int p : m_movable) {
		parts[p].center = QPointF(between(m_boxes[p].w, side), between(m_boxes[p].h, side));
		if (parts[p].turnable) parts[p].turns = int(between(0, 3.999));
		place(p);
	}

	// Simulated annealing: make a small random change, and keep it if it is
	// better. At first keep many that are worse too, so as not to get stuck.
	double pairs = double(m_boxes.size() * m_boxes.size());
	for (const auto & net : m_nets) pairs += double(net.size() * net.size());
	joinNets();
	pairs += double(m_lines.size() * m_lines.size());
	const int steps = int(std::clamp(2.5e8 / pairs, 30000.0, 300000.0));
	const double hot = 60, cold = 0.05;
	double overlapCost = 1;
	double now = score(overlapCost);
	for (int step = 0; step < steps; step++) {
		const double progress = double(step) / steps;
		const double heat = hot * std::pow(cold / hot, progress);
		if (step % 500 == 0) {
			overlapCost = 1 + (OverlapCost - 1) * progress;
			now = score(overlapCost);
		}

		const int a = m_movable[size_t(between(0, double(m_movable.size()) - 0.001))];
		int b = -1;
		const BoardArranger::Part oldA = parts.at(a);
		BoardArranger::Part oldB;
		const double choice = between(0, 1);
		if (choice < 0.12 && m_movable.size() > 1) {
			b = m_movable[size_t(between(0, double(m_movable.size()) - 0.001))];
			if (b == a) continue;
			oldB = parts.at(b);
			std::swap(parts[a].center, parts[b].center);
		}
		else if (choice < 0.3 && parts.at(a).turnable) {
			parts[a].turns = (parts.at(a).turns + int(between(1, 3.999))) % 4;
		}
		else {
			const double reach = 0.2 + side * 0.5 * (1 - progress) * (1 - progress);
			parts[a].center += QPointF(between(-reach, reach), between(-reach, reach));
		}
		place(a);
		if (b >= 0) place(b);

		const double then = score(overlapCost);
		if (then <= now || between(0, 1) < std::exp((now - then) / heat)) {
			now = then;
			continue;
		}
		parts[a] = oldA;
		place(a);
		if (b >= 0) {
			parts[b] = oldB;
			place(b);
		}
	}

	// Push apart whatever still touches, then tidy up without making anything worse.
	now = score(OutsideCost);
	for (int step = 0; step < steps / 4; step++) {
		const int a = m_movable[size_t(between(0, double(m_movable.size()) - 0.001))];
		const QPointF old = parts.at(a).center;
		const double reach = step % 4 == 0 ? 3 : 0.3;
		QPointF move(between(-reach, reach), between(-reach, reach));
		if (step % 3 == 0) move.setX(0);
		if (step % 3 == 1) move.setY(0);
		parts[a].center += move;
		place(a);
		const double then = score(OutsideCost);
		if (then <= now) now = then;
		else {
			parts[a].center = old;
			place(a);
		}
	}
}

}

QPointF BoardArranger::turned(QPointF point, int turns)
{
	for (int i = 0; i < ((turns % 4) + 4) % 4; i++) point = QPointF(-point.y(), point.x());		// y goes down
	return point;
}

bool BoardArranger::arrange(unsigned int seed)
{
	struct Result { QList<Part> parts; double score; bool fits; };
	auto attempt = [this](unsigned int number) {
		Attempt one(*this, number);
		one.run();
		bool fits = one.fits();
		if (fits && one.offEdge() > Tiny) {
			QList<Side> sides;
			double distance;
			for (int i = 0; i < one.parts.count(); i++) sides << one.nearestSide(size_t(i), one.edges(), distance);
			fits = one.offEdge() < NearEdge;
			one.moveToSides(one.edges(), sides);
			fits = fits && one.fits();
		}
		return Result { one.parts, one.score(OutsideCost), fits };
	};
	// half of them at a time, so that the computer can do other things too
	QList<Result> results;
	for (int i = 0; i < Tries; i += 4) {
		std::vector<std::future<Result>> running;
		for (int j = i; j < std::min(i + 4, Tries); j++) running.push_back(std::async(std::launch::async, attempt, seed * 1000 + unsigned(j)));
		for (auto & result : running) results.append(result.get());
	}
	const Result * best = nullptr;
	for (const Result & result : std::as_const(results)) {
		if (result.fits && (best == nullptr || result.score < best->score)) best = &result;
	}
	if (best == nullptr) return false;
	parts = best->parts;
	return true;
}

void BoardArranger::moveToSides(const QSizeF & board, const QList<Side> & sides)
{
	Attempt now(*this, 1);
	now.moveToSides(board, sides);
	parts = now.parts;
}

BoardArranger::Side BoardArranger::sideOf(int part) const
{
	const Attempt now(*this, 1);
	double distance;
	const Side side = now.nearestSide(size_t(part), now.edges(), distance);
	return distance < 0.01 ? side : NoSide;
}

QSizeF BoardArranger::boardSize() const { return Attempt(*this, 1).extent(); }
bool BoardArranger::hasOverlaps() const { return !Attempt(*this, 1).fits(); }

double BoardArranger::connectionLength() const
{
	Attempt now(*this, 1);
	now.joinNets();
	return now.m_length;
}

int BoardArranger::crossings() const
{
	Attempt now(*this, 1);
	now.joinNets();
	return countCrossings(now.m_lines);
}
