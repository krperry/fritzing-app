/*******************************************************************

Part of the Fritzing project - http://fritzing.org
Copyright (c) 2007-2019 Fritzing

Fritzing is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or

Fritzing is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Fritzing.  If not, see <http://www.gnu.org/licenses/>.

********************************************************************/

#include <QSizeGrip>
#include <QStatusBar>
#include <QtDebug>
#include <QApplication>
#include <QShortcut>
#include <QShowEvent>
#include <QTabBar>
#include <QTabWidget>
#include <QComboBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QTimer>
#include <memory>

#include "mainwindow.h"
#include "fdockwidget.h"
#include "debugdialog.h"

#include "dock/layerpalette.h"
#include "accessibility/announce.h"
#include "accessibility/breadboardgridpanel.h"
#include "accessibility/circuitlistpanel.h"
#include "accessibility/focusoutline.h"
#include "accessibility/quietaccessible.h"
#include "infoview/htmlinfoview.h"
#include "partsbinpalette/binmanager/binmanager.h"
#include "partsbinpalette/partsbinpalettewidget.h"
#include "partsbinpalette/partsbinview.h"
#include "sketch/breadboardsketchwidget.h"
#include "sketch/pcbsketchwidget.h"
#include "sketch/schematicsketchwidget.h"
#include "sketch/welcomeview.h"
#include "waitpushundostack.h"
#include "program/programtab.h"
#include "program/programwindow.h"
#include "utils/fileprogressdialog.h"
#include "utils/fsizegrip.h"
#include "utils/misc.h"


/////////////////////////////////////

static constexpr int PartsBinMinHeight = 100;
static constexpr int UndoHistoryDefaultHeight = 70;
static constexpr int BreadboardGridMinHeight = 200;
static constexpr int BreadboardGridDefaultHeight = 320;
static constexpr int InspectorDelay = 100;
static constexpr int ReturnDelay = 250;		// ms
static constexpr int InspectorRetryDelay = 20;
static constexpr int InspectorRetries = 50;
static constexpr int UndoHistoryMinHeight = UndoHistoryDefaultHeight;
const int MainWindow::DockMinWidth = 130;
const int MainWindow::DockMinHeight = 30;

///////////////////////////////////////

void MainWindow::dockChangeActivation(bool activate, QWidget * originator) {
	Q_UNUSED(activate);
	Q_UNUSED(originator);
	if (!m_closing) {
		m_sizeGrip->rearrange();
	}

}

void MainWindow::createDockWindows()
{
	auto * widget = new QWidget();
	widget->setMinimumHeight(0);
	widget->setMaximumHeight(0);

	QuietAccessible::makeQuiet(makeDock(BinManager::Title, m_binManager, PartsBinMinHeight, PartsBinHeightDefault/*, Qt::LeftDockWidgetArea*/));
	Q_FOREACH (QTabBar * bar, m_binManager->findChildren<QTabBar *>()) QuietAccessible::makeQuiet(bar);

	QuietAccessible::makeQuiet(makeDock(tr("Inspector", "dock widget title"), m_infoView, InfoViewMinHeight, InfoViewHeightDefault));

	makeDock(tr("Undo History", "dock widget title"), m_undoView, UndoHistoryMinHeight, UndoHistoryDefaultHeight)->hide();
	m_undoView->setMinimumSize(DockMinWidth, UndoHistoryMinHeight);

	//: Title of the view-layers visibility palette (show/hide display layers).
	//: "Layers" in the graphics sense — not the copper stackup.
	makeDock(tr("Layers", "dock widget title"), m_layerPalette, DockMinWidth, DockMinHeight)->hide();
	m_layerPalette->setMinimumSize(DockMinWidth, DockMinHeight);
	m_layerPalette->setShowAllLayersAction(m_showAllLayersAct);
	m_layerPalette->setHideAllLayersAction(m_hideAllLayersAct);

	if (m_breadboardGridPanel != nullptr) {
		m_breadboardGridDock = makeDock(tr("Breadboard Grid", "dock widget title"), m_breadboardGridPanel, BreadboardGridMinHeight, BreadboardGridDefaultHeight, Qt::BottomDockWidgetArea);
		QuietAccessible::makeQuiet(m_breadboardGridDock);
		m_breadboardGridDock->hide();
	}
	if (m_circuitListPanel != nullptr) {
		m_circuitListDock = makeDock(tr("Circuit List", "dock widget title"), m_circuitListPanel, BreadboardGridMinHeight, BreadboardGridDefaultHeight, Qt::BottomDockWidgetArea);
		QuietAccessible::makeQuiet(m_circuitListDock);
		m_circuitListDock->hide();
		// also when a tab is clicked
		connect(qobject_cast<QTabWidget *>(m_tabWidget), &QTabWidget::currentChanged, this, [this]() {
			if (currentTabWidget() == m_schematicWidget) m_circuitListPanel->setView(m_schematicGraphicsView);
			else if (currentTabWidget() == m_pcbWidget) m_circuitListPanel->setView(m_pcbGraphicsView);
		});
	}

	if (m_programView == nullptr) {
		m_windowMenu->addSeparator();
		m_windowMenu->addAction(m_openProgramWindowAct);
	}

#ifndef QT_NO_DEBUG
	m_windowMenu->addSeparator();
	m_windowMenu->addAction(m_toggleDebuggerOutputAct);
#endif

	m_windowMenuSeparator = m_windowMenu->addSeparator();
}

FDockWidget * MainWindow::makeDock(const QString & title, QWidget * widget, int dockMinHeight, int dockDefaultHeight, Qt::DockWidgetArea area, DockFactory dockFactory) {
	FDockWidget * dock = ((dockFactory) != nullptr ? dockFactory(title, this) : new FDockWidget(title, this));
	dock->setObjectName(title);
	dock->setWidget(widget);
	widget->setParent(dock);
	widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	connect(dock, SIGNAL(positionChanged()), this, SLOT(keepMargins()));
	connect(dock, SIGNAL(topLevelChanged(bool)), this, SLOT(keepMargins()));
	connect(dock, SIGNAL(visibilityChanged(bool)), this, SLOT(keepMargins()));

	return dockIt(dock, dockMinHeight, dockDefaultHeight, area);
}

FDockWidget *MainWindow::dockIt(FDockWidget* dock, int dockMinHeight, int dockDefaultHeight, Qt::DockWidgetArea area) {
	dock->setAllowedAreas(area);
	addDockWidget(area, dock);
	if (m_windowMenu != nullptr) {
		QString title = dock->windowTitle();
		if (title.isEmpty()) {
			title = "Dock Widget";  // Fallback title
		}

		QAction *tristateAction = new QAction(title, this);
		tristateAction->setCheckable(true);
		tristateAction->setProperty("dockTristate", true);
		
		// Track tristate in action data: 0=unchecked, 1=partial, 2=checked
		int initialState = 0;
		if (dock->isVisible()) {
			initialState = dock->isFloating() ? 2 : 1;
		}
		tristateAction->setData(initialState);
		tristateAction->setChecked(initialState > 0);
		
		// Helper function to update action visual state and status tip
		auto updateActionState = [tristateAction, title](int state) {
			tristateAction->setData(state);
			
			// Create status tip with current state first in the cycling sequence
			QString sequence;
			switch (state) {
			case 0: // Unchecked - invisible (no icon, unchecked)
				tristateAction->setChecked(false);
				tristateAction->setIcon(QIcon());
				sequence = tr("Hidden → Docked → Floating", "dock widget state cycle sequence starting from hidden");
				break;
			case 1: // Partial - visible and docked (no icon, checked - uses default checkbox)
				tristateAction->setChecked(true);
				tristateAction->setIcon(QIcon());
				sequence = tr("Docked → Floating → Hidden", "dock widget state cycle sequence starting from docked");
				break;
			case 2: // Checked - visible and floating (float icon)
				tristateAction->setChecked(true);
				tristateAction->setIcon(QIcon(":/resources/images/icons/dockWidgetFloatNormal_icon.png"));
				sequence = tr("Floating → Hidden → Docked", "dock widget state cycle sequence starting from floating");
				break;
			}
			
			QString statusTip = tr("%1 - Click to cycle: %2", "dock widget status tip: %1=dock name, %2=cycle sequence")
									.arg(title)
									.arg(sequence);
			tristateAction->setStatusTip(statusTip);
		};
		
		updateActionState(initialState);

		// Handle tristate cycling on click
		connect(tristateAction, &QAction::triggered, [dock, updateActionState, tristateAction]() {
			int currentState = tristateAction->data().toInt();
			int nextState = (currentState + 1) % 3;  // Cycle 0->1->2->0
			
			switch (nextState) {
			case 0: // Unchecked - invisible
				dock->setVisible(false);
				break;
			case 1: // Partial - visible and docked
				dock->setVisible(true);
				dock->setFloating(false);
				break;
			case 2: // Checked - visible and floating
				dock->setVisible(true);
				dock->setFloating(true);
				break;
			}
			
			updateActionState(nextState);
		});
		
		// Update action when dock state changes externally
		connect(dock, &QDockWidget::visibilityChanged, [updateActionState, dock](bool visible) {
			int newState = 0;
			if (visible) {
				newState = dock->isFloating() ? 2 : 1;
			}
			updateActionState(newState);
		});
		
		connect(dock, &QDockWidget::topLevelChanged, [updateActionState](bool floating) {
			int newState = floating ? 2 : 1;
			updateActionState(newState);
		});
		
		m_windowMenu->addAction(tristateAction);
	}

	dock->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	dock->setMinimumSize(DockMinWidth, dockMinHeight);
	dock->resize(DockWidthDefault, dockDefaultHeight);
	connect(dock, SIGNAL(dockChangeActivationSignal(bool, QWidget *)), this, SLOT(dockChangeActivation(bool, QWidget *)));
	connect(dock, SIGNAL(destroyed(QObject *)), qApp, SLOT(topLevelWidgetDestroyed(QObject *)));
	connect(dock, SIGNAL(dockChangeActivationSignal(bool, QWidget *)), qApp, SLOT(changeActivation(bool, QWidget *)), Qt::DirectConnection);

	m_docks << dock;

	return dock;
}

FDockWidget *MainWindow::newTopWidget() {
	int topMostY = 10000;
	FDockWidget *topWidget = nullptr;
	Q_FOREACH(FDockWidget* dock, m_docks) {
		if(/*!dock->isFloating() && dock->isVisible() &&*/
		    dockWidgetArea(dock) == Qt::RightDockWidgetArea
		    && dock->pos().y() < topMostY) {
			topMostY = dock->pos().y();
			topWidget = dock;
		}
	}
	return topWidget;
}

FDockWidget *MainWindow::newBottomWidget() {
	int bottomMostY = -1;
	FDockWidget *bottomWidget = nullptr;
	Q_FOREACH(FDockWidget* dock, m_docks) {
		if(!dock->isFloating() && dock->isVisible() &&
		        dockWidgetArea(dock) == Qt::RightDockWidgetArea
		        && dock->pos().y() > bottomMostY) {
			bottomMostY = dock->pos().y();
			bottomWidget = dock;
		}
	}
	return bottomWidget;
}

void MainWindow::keepMargins() {
	if (m_dontKeepMargins) return;

	/*FDockWidget* newTopWidget = this->newTopWidget();
	if(m_topDock != newTopWidget) {
		removeMargin(m_topDock);
		m_topDock = newTopWidget;
		if(m_topDock) m_oldTopDockStyle = m_topDock->styleSheet();
		addTopMargin(m_topDock);
	}*/

	FDockWidget* newBottomWidget = this->newBottomWidget();
	if(m_bottomDock != newBottomWidget) {
		removeMargin(m_bottomDock);
		m_bottomDock = newBottomWidget;
		if(m_bottomDock != nullptr) m_oldBottomDockStyle = m_bottomDock->styleSheet();
		addBottomMargin(m_bottomDock);
		m_sizeGrip->raise();
	}
}


void MainWindow::removeMargin(FDockWidget* dock) {
	if(dock != nullptr) {
		dockMarginAux(dock, "", m_oldBottomDockStyle);
	}
}

void MainWindow::addTopMargin(FDockWidget* dock) {
	if(dock != nullptr) dockMarginAux(dock, "topMostDock", dock->widget()->styleSheet());
}

void MainWindow::addBottomMargin(FDockWidget* dock) {
	if(dock != nullptr) {
		if(qobject_cast<BinManager*>(dock->widget()) != nullptr) {
			// already has enough space
		} else {
			dockMarginAux(dock, "bottomMostDock", dock->widget()->styleSheet());
		}
	}
}


void MainWindow::dockMarginAux(FDockWidget* dock, const QString &name, const QString &style) {
	if(dock != nullptr) {
		dock->widget()->setObjectName(name);
		dock->widget()->setStyleSheet(style);
		dock->setStyleSheet(dock->styleSheet());
	} else {
		DebugDialog::debug("Couldn't get the dock widget", DebugDialog::Warning);
	}

}

void MainWindow::dontKeepMargins() {
	m_dontKeepMargins = true;
}

void MainWindow::initDock() {
	m_layerPalette = new LayerPalette(this);

	m_infoView = new HtmlInfoView();
	m_infoView->init(false);
	connect(m_infoView, SIGNAL(clickObsoleteSignal(qint64)), this, SLOT(migrateObsoletePart(qint64)));

	if (m_fileProgressDialog != nullptr) {
		m_fileProgressDialog->setValue(49);
	}

	//DebugDialog::debug("after html view");

	m_binManager = new BinManager(m_referenceModel, m_infoView, m_undoStack, this);
	m_binManager->initStandardBins();

	m_breadboardGridPanel = new BreadboardGridPanel(m_breadboardGraphicsView, m_undoStack, this);
	m_breadboardGridPanel->hide();
	m_breadboardGridPanel->setSketchName([this]() { return fileName(); });
	m_breadboardGridPanel->setSimulator(m_simulator);
	m_breadboardGridPanel->setPcb(m_pcbGraphicsView);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::boardFilesRequested, this, &MainWindow::saveBoardFiles);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::arrangePartsRequested, this, &MainWindow::arrangeParts);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::makePcbRequested, this, &MainWindow::makePcb);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::makePartRequested, this, &MainWindow::makePart);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::helpRequested, this, [this]() { m_keyboardHelpAct->trigger(); });
	connect(m_breadboardGridPanel, &BreadboardGridPanel::swapPartRequested, this, &MainWindow::swapSelectionForProp);
	connect(m_breadboardGridPanel, &BreadboardGridPanel::editPartRequested, this, [this](const QString & partName, const QStringList & fields) {
		// the Inspector shows the selected part a moment later
		QTimer::singleShot(InspectorDelay, this, [this, partName, fields]() { focusPartValue(partName, fields, InspectorRetries); });
	});

	m_circuitListPanel = new CircuitListPanel(m_breadboardGraphicsView, m_undoStack, this);
	m_circuitListPanel->hide();
	m_circuitListPanel->setView(m_schematicGraphicsView);

	//DebugDialog::debug("after creating bins");
	if (m_fileProgressDialog != nullptr) {
		m_fileProgressDialog->setValue(89);
	}
}

void MainWindow::moreInitDock() {
	//DebugDialog::debug("create view switcher");

	createDockWindows();

	if (m_fileProgressDialog != nullptr) {
		m_fileProgressDialog->setValue(93);
	}
}


void MainWindow::showBreadboardGrid() {
	if (m_breadboardGridPanel == nullptr || m_breadboardGridDock == nullptr) return;

	showBreadboardView();
	m_breadboardGridDock->show();
	m_breadboardGridDock->raise();
	if (m_breadboardGridDock->isFloating()) m_breadboardGridDock->activateWindow();
	m_breadboardGridPanel->focusGrid();
}

/** The user asked for the grid. */
void MainWindow::exploreBreadboardGrid() {
	showBreadboardGrid();
	if (m_breadboardGridPanel != nullptr) m_breadboardGridPanel->sayIfEmpty();
}

void MainWindow::focusPartValue(const QString & partName, const QStringList & mainFields, int retries) {
	if (m_infoView == nullptr) return;
	for (QWidget * parent = m_infoView; parent != nullptr; parent = parent->parentWidget()) {
		if (auto * dock = qobject_cast<QDockWidget *>(parent)) {
			dock->show();
			dock->raise();
			break;
		}
	}

	// its main value, or one that can be typed, or else the first choice
	QWidget * field = nullptr;
	bool fieldIsTyped = false;
	bool mainFieldFound = false, mainFieldHidden = false;
	Q_FOREACH (QWidget * child, m_infoView->findChildren<QWidget *>()) {
		if (!child->isEnabled() || !child->objectName().startsWith("infoView")) continue;
		auto * box = qobject_cast<QComboBox *>(child);
		auto * edit = qobject_cast<QLineEdit *>(child);
		const bool typed = (box != nullptr && box->isEditable()) || (edit != nullptr && !edit->isReadOnly() && edit->objectName() == "infoViewLineEdit");
		if (box == nullptr && !typed) continue;
		const bool isMain = mainFields.contains(child->accessibleName(), Qt::CaseInsensitive);
		if (!child->isVisible()) {
			if (isMain) mainFieldHidden = true;
			continue;
		}
		if (isMain) {
			field = child;
			mainFieldFound = true;
			break;
		}
		if (field == nullptr || (typed && !fieldIsTyped)) {
			field = child;
			fieldIsTyped = typed;
		}
	}
	if (!mainFieldFound && mainFieldHidden && retries > 0) {
		// the Inspector has just been filled again, and shows its new fields a moment later
		QTimer::singleShot(InspectorRetryDelay, this, [this, partName, mainFields, retries]() { focusPartValue(partName, mainFields, retries - 1); });
		return;
	}
	if (field == nullptr) {
		Accessibility::announce(QApplication::focusWidget(), tr("%1 has no values to change").arg(partName));
		return;
	}
	field->window()->activateWindow();
	field->setFocus(Qt::ShortcutFocusReason);
	Accessibility::announce(field, tr("Inspector, %1. Press %2 to go back to the grid.")
		.arg(partName, m_showBreadboardGridAct->shortcut().toString(QKeySequence::NativeText)));
}

void MainWindow::focusNextArea() {
	focusArea(1);
}

void MainWindow::focusPreviousArea() {
	focusArea(-1);
}

static QString nameToRead(QWidget * widget) {
	if (!widget->accessibleName().isEmpty()) return widget->accessibleName();
	QAccessibleInterface * item = QAccessible::queryAccessibleInterface(widget);
	return (item != nullptr) ? item->text(QAccessible::Name) : QString();		// such as from its label
}

void MainWindow::focusArea(int direction) {
	struct Area { QString name; QWidget * widget; QWidget * container; };
	QList<Area> areas;
	auto add = [&areas](const QString & name, QWidget * widget, QWidget * container) {
		if (widget != nullptr && container != nullptr && widget->isVisible()) areas.append({name, widget, container});
	};

	// F6 leaves the code for the view tabs first, then the other areas
	auto * tabs = qobject_cast<QTabWidget *>(m_tabWidget);
	ProgramTab * codeTab = (m_programView != nullptr && m_programView->isVisible()) ? m_programView->currentProgramTab() : nullptr;
	if (codeTab != nullptr) {
		add(tr("Code buttons"), codeTab->firstControl(), codeTab);
		add(tr("Code"), codeTab->codeEditor(), codeTab->codeEditor());
		add(tr("Views"), tabs->tabBar(), tabs);
	}

	if (m_breadboardGridPanel != nullptr) {
		add(tr("Breadboard grid"), m_breadboardGridPanel->gridWidget(), m_breadboardGridPanel);
	}
	if (m_circuitListPanel != nullptr) add(tr("Circuit list"), m_circuitListPanel->listWidget(), m_circuitListPanel);
	if (m_binManager != nullptr && m_binManager->currentBin() != nullptr) {
		add(tr("Parts"), dynamic_cast<QWidget *>(m_binManager->currentBin()->currentView()), m_binManager);
	}
	if (m_infoView != nullptr) {
		// the first field that can be used, not the scroll area around it
		QWidget * field = m_infoView;
		Q_FOREACH (QWidget * child, m_infoView->findChildren<QWidget *>()) {
			if (child->isVisible() && child->isEnabled() && (child->focusPolicy() & Qt::TabFocus)) {
				field = child;
				break;
			}
		}
		add(tr("Inspector"), field, m_infoView);
	}
	if (codeTab == nullptr) add(tr("Views"), tabs->tabBar(), tabs);
	if (areas.isEmpty()) return;

	QWidget * focused = QApplication::focusWidget();
	int current = -1;
	for (int i = 0; i < areas.count(); i++) {
		QWidget * container = areas.at(i).container;
		if (focused == nullptr || (focused != container && !container->isAncestorOf(focused))) continue;
		// one area can be inside another: the innermost one counts
		if (current < 0 || areas.at(current).container->isAncestorOf(container)) current = i;
	}
	const int next = (current < 0) ? 0 : (current + direction + areas.count()) % areas.count();
	const Area & area = areas.at(next);
	area.widget->window()->activateWindow();
	Accessibility::QuietFocusMove quiet;		// read it once, with the name of the area
	area.widget->setFocus(Qt::ShortcutFocusReason);
	if (m_breadboardGridPanel != nullptr && area.widget == m_breadboardGridPanel->gridWidget()) m_breadboardGridPanel->setArrival(area.name);
	else if (m_circuitListPanel != nullptr && area.widget == m_circuitListPanel->listWidget()) m_circuitListPanel->setArrival(area.name);
	else if (area.widget != tabs->tabBar()) {
		const QString name = nameToRead(area.widget);
		// a screen reader reads the name of what is around the control, too
		bool named = name.startsWith(area.name);
		for (QWidget * around = area.widget->parentWidget(); around != nullptr && !named; around = around->parentWidget()) {
			named = around->accessibleName() == area.name;
			if (around == area.container) break;
		}
		if (!named) Accessibility::readAs(area.widget, tr("%1. %2", "name of an area, name of a control in it").arg(area.name, name));
	}
}

void MainWindow::createViewTabShortcuts() {
	if (m_breadboardGridPanel == nullptr) return;		// not in the parts editor

	// Shortcuts for the whole window. Left to themselves, the tabs inside the
	// code view and the parts bin keep Ctrl+Tab, and the docks ignore it.
	auto add = [this](const QKeySequence & key, int direction) {
		auto * shortcut = new QShortcut(key, this);
		connect(shortcut, &QShortcut::activated, this, [this, direction]() { stepViewTab(direction); });
	};
#ifdef Q_OS_MACOS
	// Qt::CTRL is the Command key on a Mac, where Command+Tab switches
	// between applications. Qt::META is the Control key.
	const Qt::KeyboardModifier tabKey = Qt::MetaModifier;
#else
	const Qt::KeyboardModifier tabKey = Qt::ControlModifier;
#endif
	add(QKeySequence(tabKey | Qt::Key_Tab), 1);
	add(QKeySequence(tabKey | Qt::ShiftModifier | Qt::Key_Tab), -1);
	FocusOutline::install();
	QuietAccessible::makeQuiet(qobject_cast<QTabWidget *>(m_tabWidget)->tabBar());
	connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
		if (state != Qt::ApplicationActive) m_away = true;
		// another window or a dialog may be the one that is used next
		else QTimer::singleShot(0, this, [this]() { if (!isActiveWindow()) m_away = false; });
	});

	// The View menu is hidden in the code view, and shortcuts that belong only
	// to a hidden menu do nothing.
	addActions({m_showBreadboardGridAct, m_nextAreaAct, m_previousAreaAct});

	// for screen readers only; nothing is shown
	m_breadboardGraphicsView->setAccessibleName(tr("Breadboard picture"));
	m_breadboardGraphicsView->setAccessibleDescription(tr("To explore the breadboard with the keyboard, press %1")
		.arg(m_showBreadboardGridAct->shortcut().toString(QKeySequence::NativeText)));
	m_schematicGraphicsView->setAccessibleName(tr("Schematic picture"));
	m_pcbGraphicsView->setAccessibleName(tr("PCB picture"));
}

void MainWindow::stepViewTab(int direction) {
	auto * tabs = qobject_cast<QTabWidget *>(m_tabWidget);
	if (tabs == nullptr || tabs->count() == 0) return;

	int next = tabs->currentIndex();
	do {
		next = (next + direction + tabs->count()) % tabs->count();
	} while (next != tabs->currentIndex() && !tabs->isTabEnabled(next));

	// On the way, Qt moves the focus through other controls. Only the control
	// it lands on is read, and its name says which tab and sketch this is.
	Accessibility::QuietFocusMove quiet;
	tabs->setCurrentIndex(next);
	focusCurrentView();

	nameArrival();
}

/** Puts the names of the sketch and the view in the next reading of the focused control. */
void MainWindow::nameArrival() {
	auto * tabs = qobject_cast<QTabWidget *>(m_tabWidget);
	const int current = tabs->currentIndex();
	const QString sketch = QFileInfo(fileName()).completeBaseName();
	const QString view = tabs->tabText(current).trimmed();
	const QString arrival = tr("%1. %2 tab selected", "sketch name, view name").arg(sketch, view);
	QWidget * focused = QApplication::focusWidget();
	if (focused == nullptr) return;
	if (focused == m_breadboardGridPanel->gridWidget()) {
		m_breadboardGridPanel->setArrival(arrival);
	}
	else if (m_circuitListPanel != nullptr && focused == m_circuitListPanel->listWidget()) {
		m_circuitListPanel->setArrival(arrival);
	}
	else if (focused == tabs->tabBar()) {
		// screen readers say themselves that it is a tab, and selected
		tabs->tabBar()->setAccessibleTabName(current, tr("%1. %2", "sketch name, view name").arg(sketch, view));
		Accessibility::untilFocusLeaves(focused, [tabs, current]() { tabs->tabBar()->setAccessibleTabName(current, QString()); });
	}
	else if (qobject_cast<SketchWidget *>(focused) != nullptr) {
		Accessibility::readAs(focused, tr("%1. Picture", "sketch and view name").arg(arrival));
	}
	else if (m_programView != nullptr && m_programView->currentProgramTab() != nullptr && focused == m_programView->currentProgramTab()->codeEditor()) {
		Accessibility::readAs(focused, tr("%1. Editor", "sketch and view name").arg(arrival));
	}
	else {
		Accessibility::readAs(focused, tr("%1. %2", "sketch and view name, name of a control").arg(arrival, nameToRead(focused)));
	}
}

/** Goes to the list of what is in the picture, if it is of use, or else to the picture. */
void MainWindow::focusPicture(PCBSketchWidget * view) {
	const bool listOpen = m_circuitListDock != nullptr && m_circuitListDock->isVisible();
	if (m_circuitListDock == nullptr || (!listOpen && !Accessibility::screenReaderRunning())) {
		view->setFocus(Qt::ShortcutFocusReason);
		return;
	}
	m_circuitListPanel->setView(view);
	// in the same place as the grid, so that the picture keeps its room
	if (m_breadboardGridDock != nullptr && !m_circuitListDock->isFloating() && !m_breadboardGridDock->isFloating()
		&& !tabifiedDockWidgets(m_breadboardGridDock).contains(m_circuitListDock)) tabifyDockWidget(m_breadboardGridDock, m_circuitListDock);
	m_circuitListDock->show();
	m_circuitListDock->raise();
	if (m_circuitListDock->isFloating()) m_circuitListDock->activateWindow();
	m_circuitListPanel->focusList();
}

void MainWindow::focusCurrentView() {
	auto * tabs = qobject_cast<QTabWidget *>(m_tabWidget);
	QWidget * page = currentTabWidget();
	if (tabs == nullptr || page == nullptr) return;

	if (page == m_breadboardWidget) {
		const bool gridOpen = m_breadboardGridDock != nullptr && m_breadboardGridDock->isVisible();
		if (gridOpen || Accessibility::screenReaderRunning()) showBreadboardGrid();
		else m_breadboardGraphicsView->setFocus(Qt::ShortcutFocusReason);
		return;
	}
	if (page == m_schematicWidget) {
		focusPicture(m_schematicGraphicsView);
		return;
	}
	if (page == m_pcbWidget) {
		focusPicture(m_pcbGraphicsView);
		return;
	}
	if (m_welcomeView != nullptr && (page == m_welcomeView || page->isAncestorOf(m_welcomeView))) {
		m_welcomeView->focusRecent();
		return;
	}
	if (m_programView != nullptr && page->isAncestorOf(m_programView)) {
		// Tab types a tab in the code, but Ctrl+Tab and F6 leave it
		if (ProgramTab * codeTab = m_programView->currentProgramTab()) {
			codeTab->codeEditor()->setFocus(Qt::ShortcutFocusReason);
			return;
		}
	}
	tabs->tabBar()->setFocus(Qt::ShortcutFocusReason);
}

void MainWindow::focusStartingView() {
	if (m_breadboardGridPanel == nullptr) return;

	// wait until the window and the sketch are ready
	QTimer::singleShot(0, this, [this]() {
		if (!isVisible()) return;
		// without a screen reader, leave the focus where it has always been
		if (m_breadboardGridDock->isVisible() || Accessibility::screenReaderRunning()) focusCurrentView();
	});
}

/** The user came back from another program. */
void MainWindow::readReturn() {
	if (!m_away) return;
	m_away = false;
	if (m_breadboardGridPanel == nullptr || !Accessibility::screenReaderRunning()) return;

	// Qt tells about the focus right away, before a screen reader listens to
	// this window. Tell it a moment later instead, as after Ctrl+Tab.
	auto quiet = std::make_shared<Accessibility::QuietFocusMove>();
	QTimer::singleShot(ReturnDelay, this, [this, quiet]() {
		if (!isActiveWindow()) return;
		Accessibility::makeNew(QApplication::focusWidget());
		nameArrival();
	});
}

void MainWindow::showEvent(QShowEvent * event) {
	FritzingWindow::showEvent(event);
	if (!event->spontaneous()) focusStartingView();
}

void MainWindow::saveDocks()
{
	for (int i = 0; i < children().count(); i++) {
		auto * dock = qobject_cast<FDockWidget *>(children()[i]);
		if (dock == nullptr) continue;

		//DebugDialog::debug(QString("saving dock %1").arg(dock->windowTitle()));
		dock->saveState();

		if (dock->isFloating() && dock->isVisible()) {
			//DebugDialog::debug(QString("hiding dock %1").arg(dock->windowTitle()));
			dock->hide();
		}
	}
}

void MainWindow::restoreDocks() {
	for (int i = 0; i < children().count(); i++) {
		auto * dock = qobject_cast<FDockWidget *>(children()[i]);
		if (dock == nullptr) continue;

		// DebugDialog::debug(QString("restoring dock %1").arg(dock->windowTitle()));
		dock->restoreState();
	}
}
