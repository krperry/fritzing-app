/*******************************************************************

Part of the Fritzing project - http://fritzing.org
Copyright (c) 2007-2020 Fritzing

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

#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "../mainwindow/mainwindow.h"
#include "../items/itembase.h"
#include "../simulation/ngspice_simulator.h"
#include <QElapsedTimer>
#include <QPointer>

#include <limits>

enum TransistorLeg { BASE, COLLECTOR, EMITER };

class Simulator : public QObject
{
	Q_OBJECT

public:
	Simulator(class MainWindow *mainWindow);
	~Simulator();
	bool isEnabled();
	bool isTransientSimulation();
	bool isSimulating();
	void triggerSimulation();
	void simulate();

	/** What the picture shows for one part, for reading it out. */
	struct PartResult {
		bool simulated = false;
		bool overloaded = false;		// drawn as smoke
		double current = std::numeric_limits<double>::quiet_NaN();
		double reading = std::numeric_limits<double>::quiet_NaN();	// of a multimeter
		QString screen;					// and what its screen shows
		int turning = 0;				// a motor: 1 clockwise, -1 counterclockwise
	};
	PartResult resultOf(long itemID) const { return m_results.value(itemID); }
	/** The voltage at a part's connector. False if it is not in the simulation. */
	bool voltageAt(long itemID, const QString & connectorID, double & volts);

	// Runs that show how the circuit changes over time
	void startTimedSimulation();
	bool isTimed() const { return m_isTimed; }
	bool isPlaying() const { return m_showResultsTimer->isActive(); }
	void setPaused(bool paused);
	void showStep(unsigned long step);			// this also pauses
	unsigned long currentStep() const { return m_currSimStep; }
	unsigned long lastStep() const;
	double stepTime() const { return m_simStepTime; }
	double startTime() const { return m_simStartTime; }
	double timeNow() const { return m_simStartTime + m_currSimStep * m_simStepTime; }
	bool isWholeRunReady() const;				// so every step can be read with these
	const QList<QPointer<ItemBase>> & simulatedParts() const { return m_itemBases; }	// in the schematic
	std::vector<double> voltagesAt(long itemID, const QString & connectorID);
	std::vector<double> currentVector(ItemBase * part);
	double leastMotorVolts(ItemBase * motor) { return getMaxPropValue(motor, "voltage (min)"); }

private:
	void resetTimer();

	void showSimulatorError(QWidget *parent, const QString &errorHint, const QString &spiceNetlist, const std::shared_ptr<NgSpiceSimulator>& simulator);
public slots:
	void enable(bool);
	void enableTransientSimulation(bool);
	void stopSimulation();
	void startSimulation();
	void showSimulationResults();
	std::vector<double> voltageVector(ConnectorItem *);


signals:
	void simulationStartedOrStopped(bool running);
	void simulationEnabled(bool enabled);
	void resultsShown();
	void timedRunStarted();						// just before its first resultsShown
	void timedRunFinished();

protected:
	void updateParts(QList<QPointer<ItemBase>>, int);
	void drawSmoke(ItemBase* part);
	void updateMultimeterScreen(ItemBase *, QString);
	void updateLabPowerSupplyScreen(ItemBase *, double, double);
	QString create7SegmentNumber(double);
	void removeSimItems();
	void removeSimItems(QList<QGraphicsItem *>);
	void greyOutNonSimParts(const QSet<class ItemBase *>&);
	void greyOutParts(const QList<QGraphicsItem *> &);
	void removeItemsToBeSimulated(QList<QGraphicsItem*> &);

	QChar getDeviceType (ItemBase*);
	double getMaxPropValue(ItemBase*, QString);
	QString getSymbol(ItemBase*, QString);
	double getVectorValueOrDefault(unsigned long timeStep, const std::string & vecName,  double defaultValue);
	double calculateVoltage(unsigned long, ConnectorItem *, ConnectorItem *);
	QString generateSvgPath(std::vector<double>, std::vector<double>, int, QString, double, double, double, double, double, double, double, double, QString, QString);
	double getCurrent(unsigned long, ItemBase*, QString subpartName="", double defaultValue=0.0);
	double currentForReading(unsigned long, ItemBase*);
	QString currentVectorName(ItemBase*, QString subpartName);
	void renderCurrentStep();
	qint64 animationElapsed() const;
	double getTransistorCurrent(unsigned long timeStep, QString spicePartName, TransistorLeg leg);
	double getPower(unsigned long, ItemBase*, QString subpartName="");

	//Functions to update the parts
	void updateCapacitor(unsigned long, ItemBase *);
	void updateDiode(unsigned long, ItemBase *);
	void updateLED(unsigned long, ItemBase *);
	void updateMultimeter(unsigned long, ItemBase *);
	void updateOscilloscope(unsigned long, ItemBase *);
	void updateResistor(unsigned long, ItemBase *);
	void updatePotentiometer(unsigned long, ItemBase *);
	void updateDcMotor(unsigned long, ItemBase *);
	void updateIRSensor(unsigned long, ItemBase *);
	void updateBattery(unsigned long, ItemBase *);

	bool m_simulating = false;
	MainWindow *m_mainWindow;
	std::shared_ptr<NgSpiceSimulator> m_simulator;
	QPointer<class BreadboardSketchWidget> m_breadboardGraphicsView;
	QPointer<class SchematicSketchWidget> m_schematicGraphicsView;
	double m_simStartTime, m_simStepTime, m_simEndTime;
	unsigned long m_interactionStep = 0, m_previousInteractionStep = 0, m_simNumberOfSteps;
	QHash<QString, std::vector<double>> m_previousVoltages;

	bool m_enabled = false;
	bool m_transientSimulationEnabled = false;
	bool m_transitorySimRunning = false;
	unsigned long m_previousSimTime = 0;
	bool m_debugSimResult = false;

	QList<QPointer<ItemBase>> m_itemBases;
	QHash<ItemBase *, ItemBase *> m_sch2bbItemHash;
	QHash<ConnectorItem *, int> m_connector2netHash;
	QHash<long, PartResult> m_results;
	unsigned long m_resultsStep = 0;
	bool m_timedRun = false;		// started by startTimedSimulation
	bool m_isTimed = false;			// the present run is over time, however it was started
	qint64 m_animationOffset = 0;	// ms shown before the last pause

	QTimer *m_simTimer, *m_showResultsTimer;
	unsigned long m_currSimStep, m_previousRenderedStep;
	double m_showResultsTimerInterval;
	QElapsedTimer m_elapsedAnimationTimer;
	QElapsedTimer m_elapsedSimTotalTimer;

	QString m_spiceNetlist;

	static constexpr int SimDelay = 200;
	static constexpr double HarmfulNegativeVoltage = -0.5;

};

#endif // SIMULATOR_H
