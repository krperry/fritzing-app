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

#ifndef CIRCUITLISTPANEL_H
#define CIRCUITLISTPANEL_H

#include <QHash>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QTreeWidget>
#include <QWidget>

class PCBSketchWidget;
class QUndoStack;
class SketchWidget;

/** One line of the list. Lines with the same key are the same thing after a change. */
struct CircuitRow {
	QString text;
	QString key;
	QString owner;			// said before the text when jumping here from another part
	int net = -1;			// pins with the same number are joined
	QList<CircuitRow> rows;
};

/** The list itself. Its own class for the keys. */
class CircuitTree : public QTreeWidget
{
	Q_OBJECT

public:
	explicit CircuitTree(QWidget * parent = nullptr);

Q_SIGNALS:
	void chosen(QTreeWidgetItem * item);

protected:
	bool event(QEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
};

/**
 * What the picture of a view shows, as a list to go through with the arrow
 * keys: the parts with their pins, and what is joined.
 */
class CircuitListPanel : public QWidget
{
	Q_OBJECT

public:
	CircuitListPanel(SketchWidget * breadboard, QUndoStack * undoStack, QWidget * parent = nullptr);

	void setView(PCBSketchWidget * view);
	void focusList();
	QWidget * listWidget() const { return m_tree; }
	/** Where the user is, such as the name of the tab. Said once, with the current line. */
	void setArrival(const QString & arrival);

public Q_SLOTS:
	void refresh();

protected:
	void showEvent(QShowEvent * event) override;

	struct Place {
		QStringList path;		// the current line, then the lines it is in
		QSet<QString> open;
	};
	Place placeNow() const;
	void fill(const QList<CircuitRow> & rows);
	void choose(QTreeWidgetItem * item);
	/** Say something before the line, until the user leaves it. */
	void sayBefore(QTreeWidgetItem * item, const QString & words);
	void clearSpoken();

	QPointer<SketchWidget> m_breadboard;
	QPointer<PCBSketchWidget> m_view;
	CircuitTree * m_tree = nullptr;
	QTreeWidgetItem * m_spoken = nullptr;
	QString m_signature;
	PCBSketchWidget * m_shown = nullptr;			// only compared, never used
	QHash<PCBSketchWidget *, Place> m_places;		// to come back to in each view
	QTimer m_refreshTimer;
};

#endif
