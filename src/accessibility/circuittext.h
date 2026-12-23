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

#ifndef CIRCUITTEXT_H
#define CIRCUITTEXT_H

#include <QCoreApplication>
#include <QList>
#include <QPointer>
#include <QStringList>

#include <memory>
#include <vector>

#include "breadboardgridmodel.h"

class SketchWidget;

/**
 * Describes the circuit in the breadboard view as plain text: a report of
 * what is connected, and steps for building it by hand. Everything is read
 * from the sketch when the object is made, so make a new one each time.
 */
class CircuitText
{
	Q_DECLARE_TR_FUNCTIONS(CircuitText)

public:
	struct Step {
		QString text;
		QPointer<ConnectorItem> hole;		// where to look in the grid, if anywhere
	};

	explicit CircuitText(SketchWidget * sketch);

	QString report(const QString & title) const;
	QString instructions(const QString & title, const QString & description) const;
	QList<Step> steps() const;

	static QList<ItemBase *> breadboards(SketchWidget * sketch);
	static QList<ItemBase *> parts(SketchWidget * sketch);
	// the label, title and values, such as "C1, Ceramic Capacitor, 100nF"
	static QString titleOf(ItemBase * part);

protected:
	struct Cable { QList<ConnectorItem *> ends; bool power = false; };
	enum class Phase { Parts, Wires, Power };
	struct PhasedStep { Phase phase; Step step; };

	QList<PhasedStep> phasedSteps() const;
	void collectCables(SketchWidget * sketch);
	QStringList problems() const;
	QStringList unusedPins() const;
	QStringList connections() const;
	QStringList boardDescriptions() const;
	QStringList stripContents() const;

	const BreadboardGridModel * boardOf(ConnectorItem * hole) const;
	ConnectorItem * holeOf(ConnectorItem * pin) const;
	QList<ConnectorItem *> joinedPins(ConnectorItem * pin) const;
	bool isAlone(ConnectorItem * pin) const;
	QString nameOf(ConnectorItem * connector) const;
	// a wire cannot share a hole with a leg, so this points to the strip instead
	QString buildNameOf(ConnectorItem * end) const;
	// "Pin 0 in E10" for each pin that is in a hole
	QStringList pinPlaces(ItemBase * part, QString & boardName) const;
	QString placeText(ItemBase * part) const;
	// sorts by breadboard, then column, then row
	QList<int> orderOf(ConnectorItem * hole) const;

	static bool isPower(ItemBase * part);

	std::vector<std::unique_ptr<BreadboardGridModel>> m_boards;
	QList<ItemBase *> m_parts;
	QList<Cable> m_cables;
	int m_looseWires = 0;
};

#endif
