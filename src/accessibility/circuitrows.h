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

#ifndef CIRCUITROWS_H
#define CIRCUITROWS_H

#include "circuitlistpanel.h"
#include "pcbtext.h"

/** Makes the lines of the circuit list from what is in a view. */
class CircuitRows : public PcbText
{
	Q_DECLARE_TR_FUNCTIONS(CircuitRows)

public:
	CircuitRows(PCBSketchWidget * view, SketchWidget * breadboard) : PcbText(view, breadboard) { }

	QList<CircuitRow> schematic() const;
	QList<CircuitRow> pcb() const;

protected:
	int netOf(ConnectorItem * pin) const;
	CircuitRow pinRow(ConnectorItem * pin) const;
	/** Also says which of the other pins copper has not reached yet. */
	CircuitRow copperRow(ConnectorItem * pin) const;
	QList<CircuitRow> pinRows(ItemBase * part) const;
	CircuitRow connectionsRow() const;
};

#endif
