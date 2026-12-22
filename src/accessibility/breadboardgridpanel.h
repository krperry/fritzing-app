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

#ifndef BREADBOARDGRIDPANEL_H
#define BREADBOARDGRIDPANEL_H

#include <QPointer>
#include <QTableView>
#include <QTimer>
#include <QWidget>

class BreadboardGridModel;
class ConnectorItem;
class ItemBase;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QUndoStack;
class SketchWidget;

/**
 * A table of breadboard holes that is explored with the arrow keys.
 * It never changes the sketch.
 */
class BreadboardGridView : public QTableView
{
	Q_OBJECT

public:
	explicit BreadboardGridView(QWidget * parent = nullptr);

	void goTo(const QModelIndex & index, const QString & spokenPrefix = QString());

Q_SIGNALS:
	void holeChanged(const QModelIndex & index);
	void messageReady(const QString & message);
	void partsListRequested();
	void gotFocus();

protected:
	bool event(QEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
	void focusInEvent(QFocusEvent * event) override;
	void currentChanged(const QModelIndex & current, const QModelIndex & previous) override;

	BreadboardGridModel * grid() const;
	void goToHole();
	void goToSection(int direction);
	void goToUsedHole(int direction);
	void goToPart(int direction);
	void goToNearestPart(int rowStep, int columnStep);
	void arriveAtPart(ItemBase * part, const QModelIndex & index);

	QString m_requestedPrefix;
	QPointer<ItemBase> m_currentPart;
};

class BreadboardGridPanel : public QWidget
{
	Q_OBJECT

public:
	BreadboardGridPanel(SketchWidget * sketch, QUndoStack * undoStack, QWidget * parent = nullptr);

	void focusGrid();
	QWidget * gridWidget() const;
	QWidget * partsWidget() const;

public Q_SLOTS:
	void refresh();

protected:
	void showEvent(QShowEvent * event) override;
	void hideEvent(QHideEvent * event) override;

	void updateBreadboards();
	void updateParts();
	void showMessage(const QString & message);
	void showHole(const QModelIndex & index);
	void activatePart(QTreeWidgetItem * item);
	QList<ItemBase *> breadboards() const;

	QPointer<SketchWidget> m_sketch;
	BreadboardGridModel * m_model = nullptr;
	BreadboardGridView * m_view = nullptr;
	QLabel * m_boardLabel = nullptr;
	QComboBox * m_boardBox = nullptr;
	QPlainTextEdit * m_details = nullptr;
	QTreeWidget * m_parts = nullptr;
	QTimer m_refreshTimer;
	QList<QPointer<ItemBase>> m_boards;
	QStringList m_partsSignature;
};

#endif
