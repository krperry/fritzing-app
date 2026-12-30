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

#include <QElapsedTimer>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QTableView>
#include <QTimer>
#include <QWidget>

#include <functional>

#include "heldpart.h"
#include "simulatorreader.h"

class BreadboardGridModel;
class ConnectorItem;
class ItemBase;
class ModelPart;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QUndoCommand;
class QUndoStack;
class PCBSketchWidget;
class SketchWidget;

/**
 * A table of breadboard holes that is explored with the arrow keys.
 * It never changes the sketch itself: the panel does that when asked.
 */
class BreadboardGridView : public QTableView
{
	Q_OBJECT

public:
	explicit BreadboardGridView(QWidget * parent = nullptr);

	void goTo(const QModelIndex & index, const QString & spokenPrefix = QString());
	void goToHole();
	// words read before the current hole, until the user moves on
	void setArrival(const QString & arrival);
	void setHolding(bool holding) { m_holding = holding; }

Q_SIGNALS:
	void holeChanged(const QModelIndex & index);
	void messageReady(const QString & message);
	void partsListRequested();
	void gotFocus();
	void placeRequested();
	void moveRequested();
	void rotateRequested();
	void deleteRequested();
	void bendLegsRequested();
	void besideRequested();
	void wireRequested();
	void reportRequested();
	void pcbReportRequested();
	void stepRequested(int direction);
	void editRequested();
	void simulatorRequested();
	void timedRunRequested();
	void pauseRequested();
	void timeStepRequested(int direction);
	void switchRequested(int direction);
	void historyRequested();
	void resultsRequested();
	void readingRequested();
	void useRequested();
	void colorRequested();
	void confirmRequested();
	void cancelRequested();

protected:
	bool event(QEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
	void focusInEvent(QFocusEvent * event) override;
	void focusOutEvent(QFocusEvent * event) override;
	void currentChanged(const QModelIndex & current, const QModelIndex & previous) override;

	BreadboardGridModel * grid() const;
	void goToSection(int direction);
	void goToUsedHole(int direction);
	void goToPart(int direction);
	void goToNearestPart(int rowStep, int columnStep);
	void arriveAtPart(ItemBase * part, const QModelIndex & index);

	QString m_requestedPrefix;
	QPointer<ItemBase> m_currentPart;
	bool m_holding = false;
};

class BreadboardGridPanel : public QWidget
{
	Q_OBJECT

public:
	BreadboardGridPanel(SketchWidget * sketch, QUndoStack * undoStack, QWidget * parent = nullptr);

	void focusGrid();
	void sayIfEmpty();
	void setArrival(const QString & arrival) { m_view->setArrival(arrival); }
	QWidget * gridWidget() const;
	QWidget * partsWidget() const;
	void setSimulator(Simulator * simulator);
	void setPcb(PCBSketchWidget * pcb) { m_pcb = pcb; }
	void setSketchName(const std::function<QString()> & name) { m_sketchName = name; }

public Q_SLOTS:
	void refresh();
	void showReport();
	void showPcbReport();
	void showInstructions();

Q_SIGNALS:
	// the part is selected, so the Inspector shows it
	// The fields are the names of its main values.
	void editPartRequested(const QString & partName, const QStringList & fields);
	// change a value of the selected part that makes it a different part
	void swapPartRequested(const QString & property, const QString & value);
	void helpRequested();
	void boardFilesRequested();
	void arrangePartsRequested();
	void makePcbRequested();
	void makePartRequested();

protected:
	void showEvent(QShowEvent * event) override;
	void hideEvent(QHideEvent * event) override;
	bool eventFilter(QObject * object, QEvent * event) override;

	void updateBreadboards();
	void updateParts();
	void showMessage(const QString & message);
	void showHole(const QModelIndex & index);
	void activatePart(QTreeWidgetItem * item);
	QString sketchTitle() const;
	void showText(class CircuitTextDialog & dialog);
	void goToStep(int direction);
	void editPart();
	ItemBase * currentPart() const;				// in the grid or the parts list
	void selectOnly(ItemBase * part);

	void toggleSimulator();
	void showResults();
	void toggleTimedRun();
	bool checkTimed();
	bool checkRunReady();
	void togglePause();
	void showTimeStep(unsigned long step);
	QStringList channelsNow() const;
	/** Beep for each oscilloscope channel at this step. */
	void beepChannels() const;
	/** Every LED has its own pitch, and is louder with more current. One that goes off is short and soft. */
	void beepParts(const QList<long> & on, bool goingOn, const QList<long> & off = QList<long>());
	void beepWaiting();
	/** Keeps changes until the last message is likely over, so that speech never falls behind. */
	void sayWhilePlaying(const QList<SimulatorReader::Change> & changes);
	/** The changes not said yet, and how many were left out. Forgets them. */
	QString takeUnsaid();
	void startSpeaking(const QString & text);
	/** For a moment of a paused run: the LEDs that go on, or else those that are lit. */
	void beepMoment(const QList<long> & goingOn);
	void goToTimeStep(int direction);
	void goToSwitch(int direction);
	void timedRunFinished();
	void showHistory();
	void showReading();
	void showSpeechSettings();
	void usePart();

	// Holding a part changes nothing in the sketch until it is put down.
	struct Landing { HeldPin pin; ConnectorItem * hole = nullptr; };
	bool isHolding() const;
	bool checkFree();
	void choosePart();
	void pickUp(int quarterTurns);
	// arriving: the focus is just coming back to the grid, so the message is
	// read as part of that
	void startHolding(const HeldPart & part, const QString & anchorID, bool arriving = false);
	void stopHolding();
	void cancelHolding(const QString & message);
	void turn();
	void startBendingLegs();
	void putBeside();
	void confirm();
	void putDown(const QString & pinID, const QModelIndex & index);
	QList<Landing> landings(const QModelIndex & index) const;
	QStringList problems(const QList<Landing> & landings) const;
	QString describeHeld(const QModelIndex & index) const;
	QString describePlaced(ItemBase * part) const;
	QString heldPinName(const HeldPin & pin) const;
	void updatePreview();

	// Drawing a wire changes nothing either until its second end is chosen.
	bool isWiring() const;
	void wireHere();
	void stopWiring();
	void chooseColor();
	ConnectorItem * currentConnector() const;	// in the grid or the parts list

	void deleteHere();
	void deleteItem(ItemBase * item);
	void showMenu();
	void undoIndexChanged(int index);
	QString commandName(int index) const;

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

	HeldPart m_held;
	QPointer<ModelPart> m_heldModel;	// a new part, or
	QPointer<ItemBase> m_heldItem;		// one that is being moved
	int m_anchor = -1;					// the pin that goes in the current hole
	int m_quarterTurns = 0;
	int m_bendingLeg = -1;				// which leg is being given a hole
	QHash<QString, ConnectorItem *> m_legHoles;
	bool m_keysExplained = false;
	QString m_warned;					// the warning that Enter would override

	PCBSketchWidget * m_pcb = nullptr;
	std::function<QString()> m_sketchName;
	int m_step = -1;					// of the build instructions

	QPointer<Simulator> m_simulator;
	SimulatorReader m_reader;
	bool m_justStarted = false;
	bool m_justUsed = false;
	bool m_justRestarted = false;		// a run over time, because the circuit changed
	bool m_justStepped = false;
	bool m_isJumping = false;			// to a switch, which does its own talking
	SimulatorReader::Active m_active;
	QTimer m_beepTimer;					// runs while parts beep
	QList<long> m_waitingBeeps;			// to beep after that
	QElapsedTimer m_sinceSpoken;
	int m_speakingTime = 0;				// ms that the last message takes to say, more or less
	QList<SimulatorReader::Change> m_unsaid;	// waiting for that, only the latest for each part
	int m_leftOut = 0;					// how many it replaced
	QSet<long> m_warnedParts;			// in this run

	QPointer<ConnectorItem> m_wireStart;
	bool m_wireKeysExplained = false;

	QPointer<QUndoStack> m_undoStack;
	int m_undoIndex = 0;
	int m_undoCount = 0;
	const QUndoCommand * m_nextRedo = nullptr;	// only compared, never used
	// Fritzing calls a delete "14 items", as it counts hidden pieces in other views
	QHash<const QUndoCommand *, QString> m_deleteNames;
	bool m_changing = false;
};

#endif
