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

// Runs the whole program, presses keys, and checks everything that is sent to
// a screen reader: exactly one reading for each move, with nothing extra.
// See README.md.

#include "accessibility/announce.h"
#include "accessibility/insidedialog.h"
#include "accessibility/simulatorreader.h"
#include "accessibility/speechsettings.h"
#include "accessibility/tone.h"
#include "fapplication.h"
#include "mainwindow/mainwindow.h"

#include <QAccessible>
#include <QAction>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QListWidget>
#include <QSettings>
#include <QStandardPaths>
#include <QTabWidget>
#include <QDockWidget>
#include <QGraphicsView>
#include <QMainWindow>
#include <QMenuBar>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTreeWidget>
#include <QTextStream>
#include <QTimer>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

static constexpr int Settle = 250;			// ms after a key
static constexpr int SearchTime = 900;		// ms for the part search
static constexpr int StartTime = 1500;
static constexpr int MostTabs = 40;
static constexpr int PlayTime = 4000;		// ms of a run over time to listen to

static const QString RecentName = "example.fzz";

static QTextStream out(stdout);
static QStringList readings;
static int failures = 0;
static bool onlySimulator = false;
static std::vector<Accessibility::Beeps> beeps;		// kept, not played
static QTabWidget * tabs = nullptr;

static QAccessibleInterface * focused(QAccessibleInterface * item)
{
	QAccessibleInterface * child = (item != nullptr) ? item->focusChild() : nullptr;
	return (child != nullptr) ? child : item;
}

static void check(bool good, const QString & what, const QString & detail = QString());

/** NVDA asks each item which list it is in, and reads nothing if there is no answer. */
static void checkItsList(const QString & where)
{
	QAccessibleInterface * item = focused(QAccessible::queryAccessibleInterface(QApplication::focusWidget()));
	if (item == nullptr) return;
	if (item->role() != QAccessible::ListItem && item->role() != QAccessible::TreeItem) return;
	QAccessibleSelectionInterface * list = (item->parent() != nullptr) ? item->parent()->selectionInterface() : nullptr;
	check(list != nullptr && list->selectedItems().contains(item), "the item knows its list in " + where);
}

static void listen(QAccessibleEvent * event)
{
	switch (event->type()) {
	case QAccessible::Focus:
		if (QAccessibleInterface * item = focused(event->accessibleInterface())) {
			// a list is read before its item, when the focus comes to it
			QAccessibleInterface * parent = item->parent();
			const QString list = (parent != nullptr && parent->role() == QAccessible::List) ? parent->text(QAccessible::Name) + " | " : QString();
			readings << list + item->text(QAccessible::Name);
		}
		break;
	case QAccessible::Announcement:
		readings << "message: " + static_cast<QAccessibleAnnouncementEvent *>(event)->message();
		break;
	case QAccessible::Selection:
		readings << "selection event";
		break;
	default:
		break;
	}
}

/** For a failure: nothing is read if another window took the focus. */
static QString whoHasTheFocus()
{
	QWidget * widget = QApplication::focusWidget();
	QString result = "focus: " + (widget != nullptr ? QString(widget->metaObject()->className()) : QString("nowhere"));
	result += QApplication::activeWindow() != nullptr ? ", Fritzing is active" : ", Fritzing is not active";
#ifdef Q_OS_WIN
	const HWND front = GetForegroundWindow();
	wchar_t name[200] {}, title[200] {};
	DWORD process = 0;
	if (front != nullptr) {
		GetClassNameW(front, name, 200);
		GetWindowTextW(front, title, 200);
		GetWindowThreadProcessId(front, &process);
	}
	result += QString(", in front: %1 [%2] %3").arg(QString::fromWCharArray(name), QString::fromWCharArray(title), process == GetCurrentProcessId() ? "ours" : "not ours");
#endif
	return result;
}

static void check(bool good, const QString & what, const QString & detail)
{
	out << (good ? "ok      " : "FAILED  ") << what << (good || detail.isEmpty() ? "" : "\n        got: " + detail) << "\n";
	if (!good) out << "        " << whoHasTheFocus() << "\n";
	out.flush();
	if (!good) failures++;
}

static void checkReadings(const QStringList & expected, const QString & what)
{
	check(readings == expected, what, readings.join("\n             "));
}

static InsideDialog * dialog()
{
	Q_FOREACH (QWidget * window, QApplication::topLevelWidgets()) {
		Q_FOREACH (InsideDialog * found, window->findChildren<InsideDialog *>()) {
			if (found->isVisible()) return found;
		}
	}
	return nullptr;
}

/** As real a key as possible, so that shortcuts work as they do for a person. */
static void press(int key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
	readings.clear();
#ifdef Q_OS_WIN
	const int code = (key == Qt::Key_Tab) ? VK_TAB : (key == Qt::Key_Escape) ? VK_ESCAPE : (key == Qt::Key_Return) ? VK_RETURN
				   : (key == Qt::Key_Right) ? VK_RIGHT : (key == Qt::Key_Down) ? VK_DOWN : (key == Qt::Key_F6) ? VK_F6 : (key == Qt::Key_Delete) ? VK_DELETE : key;
	BYTE before[256] {}, keys[256] {};
	GetKeyboardState(before);
	if (modifiers & Qt::ControlModifier) keys[VK_CONTROL] = keys[VK_LCONTROL] = 0x80;
	if (modifiers & Qt::ShiftModifier) keys[VK_SHIFT] = keys[VK_LSHIFT] = 0x80;
	keys[code] = 0x80;
	SetKeyboardState(keys);
	const HWND window = HWND(tabs->window()->winId());
	const bool arrow = code == VK_RIGHT || code == VK_DOWN || code == VK_DELETE;
	const LPARAM info = 1 | (LPARAM(MapVirtualKeyW(code, MAPVK_VK_TO_VSC)) << 16) | (arrow ? 1 << 24 : 0);
	SendMessageW(window, WM_KEYDOWN, code, info);
	keys[code] = 0;
	SetKeyboardState(keys);
	SendMessageW(window, WM_KEYUP, code, info | (LPARAM(3) << 30));
	SetKeyboardState(before);
#else
	QTest::keyClick(QApplication::focusWidget(), Qt::Key(key), modifiers);
#endif
	QTest::qWait(Settle);
}

/** Does something while the dialog that the key opens is there. */
static void pressAndThen(int key, Qt::KeyboardModifiers modifiers, const std::function<void()> & then)
{
	QTimer::singleShot(Settle, [then]() {
		check(dialog() != nullptr && !dialog()->isWindow(), "the dialog is inside the window");
		if (dialog() == nullptr) return;
		then();
	});
	press(key, modifiers);
}

static void escapeDialog()
{
	readings.clear();
	QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
}

static void goTo(const QString & hole)
{
	pressAndThen(Qt::Key_G, Qt::ControlModifier, [hole]() {
		readings.clear();
		QTest::keyClicks(QApplication::focusWidget(), hole);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
	});
}

static void testGrid()
{
	goTo("E4");
	check(readings.count() == 1 && readings.first().endsWith("E4, empty"), "going to a hole reads only that hole", readings.join(" / "));

	pressAndThen(Qt::Key_P, Qt::NoModifier, []() {
		QAccessibleInterface * edit = focused(QAccessible::queryAccessibleInterface(QApplication::focusWidget()));
		check(edit->text(QAccessible::Name) == "Search for a part, such as resistor:", "the search field has its name", edit->text(QAccessible::Name));
		check(edit->text(QAccessible::Accelerator).isEmpty(), "the search field has no access key", edit->text(QAccessible::Accelerator));
		escapeDialog();
	});
	checkReadings({"E4, empty"}, "Escape from the part search reads only the hole");

	pressAndThen(Qt::Key_G, Qt::ControlModifier, escapeDialog);
	checkReadings({"E4, empty"}, "Escape from Go to Hole reads only the hole");

	// JAWS reads every name around the focus, and headings and positions in a table
	QAccessibleInterface * hole = focused(QAccessible::queryAccessibleInterface(QApplication::focusWidget()));
	check(hole->role() == QAccessible::ListItem && hole->tableCellInterface() == nullptr, "a hole is not a table cell");
	QStringList around;
	for (QAccessibleInterface * up = hole->parent(); up != nullptr && up->object() != tabs->window(); up = up->parent()) {
		if (up->role() == QAccessible::Window) around << "a window";
		if (up->role() == QAccessible::Table) around << "a table";
		if (!up->text(QAccessible::Name).isEmpty()) around << up->text(QAccessible::Name);
	}
	check(around.isEmpty(), "nothing around the hole has a name", around.join(" / "));

	const int tab = tabs->currentIndex();
	pressAndThen(Qt::Key_G, Qt::ControlModifier, [tab]() {
		QWidget * edit = QApplication::focusWidget();
		press(Qt::Key_Tab, Qt::ControlModifier);
		press(Qt::Key_F6);
		check(tabs->currentIndex() == tab && QApplication::focusWidget() == edit, "keys for the window do nothing while a dialog is open");
		bool stays = true;
		for (int i = 0; i < 3; i++) {
			QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
			stays = stays && dialog()->isAncestorOf(QApplication::focusWidget());
		}
		check(stays && QApplication::focusWidget() == edit, "Tab goes around inside the dialog");
		readings.clear();
		QTest::keyClicks(edit, "E5");
		QTest::keyClick(edit, Qt::Key_Return);
	});
	check(readings.count() == 1 && readings.first().endsWith("E5, empty"), "Enter still works after Tab", readings.join(" / "));

	pressAndThen(Qt::Key_P, Qt::NoModifier, []() {
		QTest::keyClicks(QApplication::focusWidget(), "555 timer");
		QTest::qWait(SearchTime);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
		readings.clear();
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
	});
	check(readings.count() == 1 && readings.first().startsWith("Holding 555 Timer. Ground at E5."), "choosing a part reads one message", readings.join(" / "));
	press(Qt::Key_Escape);
}

static void testChooser()
{
	pressAndThen(Qt::Key_P, Qt::NoModifier, []() {
		QTest::keyClicks(QApplication::focusWidget(), "555");
		QTest::qWait(SearchTime);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
		auto * list = qobject_cast<QListWidget *>(QApplication::focusWidget());
		check(list != nullptr && list->currentItem() != nullptr && list->currentItem()->isSelected(), "Tab goes to the first result and selects it");
		QString code;
		for (int i = 0; list != nullptr && i < list->count(); i++) {
			list->setCurrentRow(i);
			const QString text = list->item(i)->data(Qt::AccessibleDescriptionRole).toString();
			if (text.contains("white-space") || text.contains("&quot;") || text.contains('<')) code = text;
		}
		check(list != nullptr && list->count() > 1 && code.isEmpty(), "descriptions have no web page code", code);
		escapeDialog();
	});
}

/** F6 goes around the window. Each area is read once. */
static void testAreas()
{
	while (tabs->currentIndex() != 1) press(Qt::Key_Tab, Qt::ControlModifier);
	QWidget * start = QApplication::focusWidget();
	int areas = 0;
	do {
		press(Qt::Key_F6);
		areas++;
		const QString name = QApplication::focusWidget()->accessibleName();
		check(readings.count() == 1, "F6 reads one thing: " + (name.isEmpty() ? QString("a tab") : name), readings.join(" / "));
	} while (QApplication::focusWidget() != start && areas < 10);
	check(QApplication::focusWidget() == start && areas >= 4, "F6 comes around again");

	QAccessibleInterface * bar = QAccessible::queryAccessibleInterface(tabs->tabBar());
	QAccessibleSelectionInterface * selection = bar->selectionInterface();
	check(selection != nullptr && selection->selectedItemCount() == 1 && selection->isSelected(bar->child(tabs->currentIndex())),
		"the tab is selected, also when the focus is elsewhere");
}

static void testTabs()
{
	const QString sketch = "Untitled Sketch. ";
	const QString hole = "E5, empty";
	const QStringList expected {
		sketch + "Welcome tab selected. Recent sketches list. " + RecentName,
		sketch + "Breadboard tab selected. " + hole,
		sketch + "Schematic tab selected. There are no parts in the schematic",
		sketch + "PCB tab selected. To check, 1",
		sketch + "Code tab selected. Editor"
	};
	const QString title = tabs->window()->windowTitle();
	for (int direction : {1, -1}) {
		for (int i = 0; i < tabs->count(); i++) {
			press(Qt::Key_Tab, direction > 0 ? Qt::ControlModifier : Qt::ControlModifier | Qt::ShiftModifier);
			const int now = tabs->currentIndex();
			checkReadings({expected.value(now)}, QString("%1 to %2").arg(direction > 0 ? "Ctrl+Tab" : "Ctrl+Shift+Tab", tabs->tabText(now).trimmed()));
			if (direction > 0) checkItsList(tabs->tabText(now).trimmed());
			// a title that changes is read again
			check(tabs->window()->windowTitle() == title, "the window title stays the same", tabs->window()->windowTitle());
		}
	}
	press(Qt::Key_F6);
	press(Qt::Key_F6, Qt::ShiftModifier);
	check(readings.count() == 1 && !readings.value(0).contains("tab selected"), "the tab and sketch are not read again later", readings.join(" / "));
	QAccessibleInterface * bar = QAccessible::queryAccessibleInterface(tabs->tabBar());
	check(bar->text(QAccessible::Name).isEmpty(), "the tab bar does not repeat the tab", bar->text(QAccessible::Name));
}

static QAccessible::Id focusedId()
{
	QAccessibleInterface * item = focused(QAccessible::queryAccessibleInterface(QApplication::focusWidget()));
	return (item != nullptr) ? QAccessible::uniqueId(item) : 0;
}

/** Goes to another program and back. */
static void leaveAndReturn()
{
#ifdef Q_OS_WIN
	const QAccessible::Id before = focusedId();
	const HWND other = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 100, 100, nullptr, nullptr, nullptr, nullptr);
	SetForegroundWindow(other);
	QTest::qWait(Settle);
	check(QGuiApplication::applicationState() != Qt::ApplicationActive, "another program is used");
	readings.clear();
	SetForegroundWindow(HWND(tabs->window()->winId()));
	QTest::qWait(2 * Settle);
	DestroyWindow(other);
	// JAWS does not read an item that it was on already
	check(focusedId() != 0 && focusedId() != before, "coming back is a new place for the screen reader");
#endif
}

static void testReturn()
{
	const QStringList expected {
		"Welcome tab selected. Recent sketches list. " + RecentName,
		"Breadboard tab selected. E5, empty",
		"Schematic tab selected. There are no parts in the schematic",
		"PCB tab selected. To check, 1",
		"Code tab selected. Editor"
	};
	for (int i = 0; i < tabs->count(); i++) {
		const int now = tabs->currentIndex();
		leaveAndReturn();
		checkReadings({"Untitled Sketch. " + expected.value(now)}, "coming back from another program reads the place once in " + tabs->tabText(now).trimmed());
		press(Qt::Key_Tab, Qt::ControlModifier);
	}
}

static void testWelcome()
{
	while (tabs->currentIndex() != 0) press(Qt::Key_Tab, Qt::ControlModifier);

	QWidget * page = tabs->currentWidget();
	Q_FOREACH (QWidget * child, page->findChildren<QWidget *>()) {
		if (child->inherits("WelcomeView")) page = child;
	}
	QObject::disconnect(page, SIGNAL(recentSketch(const QString &, const QString &)), nullptr, nullptr);	// do not really open it
	QSignalSpy opened(page, SIGNAL(recentSketch(const QString &, const QString &)));
	check(opened.isValid() && page->inherits("WelcomeView"), "the Welcome page is found");
	if (!opened.isValid()) return;
	press(Qt::Key_Return);
	check(opened.count() == 1 && opened.first().first().toString().endsWith(RecentName), "Enter opens a recent sketch");

	press(Qt::Key_Down);
	checkReadings({"second.fzz"}, "Down reads only the second sketch");
	press(Qt::Key_Down);
	checkReadings({"third.fzz"}, "Down reads only the third sketch");
	press(Qt::Key_Tab, Qt::ControlModifier);
	press(Qt::Key_Tab, Qt::ControlModifier | Qt::ShiftModifier);
	checkReadings({"Untitled Sketch. Welcome tab selected. Recent sketches list. third.fzz"}, "the Welcome page keeps the place in the list");

	leaveAndReturn();
	checkReadings({"Untitled Sketch. Welcome tab selected. Recent sketches list. third.fzz"}, "coming back keeps the place in the list");

	QStringList reached;
	bool named = true;
	QWidget * first = QApplication::focusWidget();
	for (int i = 0; i < MostTabs; i++) {
		press(Qt::Key_Tab);
		if (QApplication::focusWidget() == first || !tabs->currentWidget()->isAncestorOf(QApplication::focusWidget())) break;
		if (readings.count() != 1 || readings.first().trimmed().isEmpty() || readings.first().endsWith("| ")) named = false;
		reached << readings.join(" / ");
	}
	check(named, "everything on the Welcome page is read once, with a name", reached.join("\n             "));
	Q_FOREACH (const QString & name, QStringList({"New Sketch", "Open Sketch", "Projects", "Blog", "Next Tip", "All Tips"})) {
		check(reached.contains(name), name + " can be reached with Tab", reached.join("\n             "));
	}
	const bool tip = std::any_of(reached.begin(), reached.end(), [](const QString & name) { return name.startsWith("Tip of the Day: ") && name.length() > 25; });
	check(tip, "the tip can be read", reached.join("\n             "));

	Q_FOREACH (QLabel * label, tabs->currentWidget()->findChildren<QLabel *>("nextTip")) {
		label->setFocus();
		readings.clear();
		press(Qt::Key_Return);
		check(readings.count() == 1 && readings.first().startsWith("message: Tip of the Day: "), "Enter on Next Tip reads the new tip", readings.join(" / "));
	}
}

/** A 555 timer with a wire between two of its pins. */
static void placeTimer()
{
	while (tabs->currentIndex() != 1) press(Qt::Key_Tab, Qt::ControlModifier);
	goTo("E5");
	pressAndThen(Qt::Key_P, Qt::NoModifier, []() {
		QTest::keyClicks(QApplication::focusWidget(), "555 timer");
		QTest::qWait(SearchTime);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
	});
	press(Qt::Key_Return);
	goTo("A5");
	press(Qt::Key_W);
	goTo("A7");
	press(Qt::Key_W);
}

static QTreeWidget * openList(int tab)
{
	while (tabs->currentIndex() != tab) press(Qt::Key_Tab, Qt::ControlModifier);
	return qobject_cast<QTreeWidget *>(QApplication::focusWidget());
}

static void testSchematic()
{
	QTreeWidget * list = openList(2);
	check(list != nullptr, "the Schematic tab goes to a list");
	if (list == nullptr) return;
	check(readings.count() == 1 && readings.first().contains("Schematic tab selected. ") && readings.first().endsWith("555 Timer, 8 pins"), "the first part is read once, with the tab", readings.join(" / "));

	press(Qt::Key_Right);
	check(readings.isEmpty(), "opening a part does not read another line", readings.join(" / "));
	press(Qt::Key_Down);
	check(readings.count() == 1 && readings.first().startsWith("Ground: joined to ") && readings.first().endsWith("Output"), "a pin says what it is joined to", readings.join(" / "));
	press(Qt::Key_Down);
	check(readings.count() == 1 && readings.first().endsWith(": not connected"), "a pin says that it is not connected", readings.join(" / "));
	QTest::keyClick(list, Qt::Key_Up);
	press(Qt::Key_Return);
	check(readings.count() == 1 && readings.first().contains(". Output: joined to "), "Enter goes to the other end, and says the part", readings.join(" / "));

	const int before = list->topLevelItemCount();
	press(Qt::Key_Delete);
	QTest::qWait(Settle);
	check(list->topLevelItemCount() == before, "Delete in the list deletes nothing");
	QStringList around;
	for (QAccessibleInterface * up = focused(QAccessible::queryAccessibleInterface(list))->parent(); up != nullptr && up->object() != tabs->window(); up = up->parent()) {
		if (!up->text(QAccessible::Name).isEmpty()) around << up->text(QAccessible::Name);
	}
	check(around.isEmpty(), "nothing around the line has a name", around.join(" / "));
}

static void testPcb()
{
	QTreeWidget * list = openList(3);
	check(list != nullptr, "the PCB tab goes to a list");
	if (list == nullptr) return;
	check(readings.count() == 1 && readings.first().contains("PCB tab selected. To check, "), "the problems are read first, with the tab", readings.join(" / "));
	press(Qt::Key_Down);
	check(readings.count() == 1 && readings.first().startsWith("Board: ") && readings.first().contains("millimeters wide"), "the size of the board can be read", readings.join(" / "));
	press(Qt::Key_Down);
	check(readings.count() == 1 && readings.first().contains("555 Timer") && readings.first().contains("from the left"), "a part says where it is", readings.join(" / "));
	press(Qt::Key_Right);
	press(Qt::Key_Down);
	check(readings.count() == 1 && readings.first().startsWith("Ground: no copper yet to ") && readings.first().endsWith("Output"), "a pin says that copper is missing", readings.join(" / "));

	openList(2);
	check(readings.count() == 1 && readings.first().contains("Schematic tab selected. Output: joined to "), "the schematic keeps its place", readings.join(" / "));
}

/** Opens a menu with the keyboard, and goes to a command in it. */
static QMenu * openMenu(const QString & command)
{
	auto * window = qobject_cast<QMainWindow *>(tabs->window());
	QTest::keyClick(QApplication::focusWidget(), Qt::Key_Alt);
	check(QApplication::focusWidget() == window->menuBar(), "Alt goes to the menus");
	Q_FOREACH (QAction * top, window->menuBar()->actions()) {
		if (top->menu() == nullptr || !top->isVisible()) continue;		// the views have their own Routing menus
		Q_FOREACH (QAction * action, top->menu()->actions()) {
			if (!action->text().remove('&').startsWith(command)) continue;
			window->menuBar()->setActiveAction(top);
			top->menu()->setActiveAction(action);
			QTest::qWait(Settle);
			return top->menu();
		}
	}
	return nullptr;
}

static void testMenu()
{
	while (tabs->currentIndex() != 1) press(Qt::Key_Tab, Qt::ControlModifier);
	QWidget * before = QApplication::focusWidget();

	QMenu * menu = openMenu("Make a Part");
	check(menu != nullptr && menu->isVisible(), "the menu is open");
	if (menu == nullptr) return;
	QStringList opened;
	bool inDialog = false;
	QTimer::singleShot(2 * Settle, [&opened, &inDialog]() {
		opened = readings;
		QWidget * dialog = QApplication::activeModalWidget();
		inDialog = dialog != nullptr && dialog->isAncestorOf(QApplication::focusWidget());
		check(dialog != nullptr && !dialog->accessibleDescription().isEmpty(), "NVDA does not collect the text of the dialog");
		if (dialog != nullptr) QTest::keyClick(dialog, Qt::Key_Escape);
	});
	readings.clear();
	QTest::keyClick(menu, Qt::Key_Return);
	QTest::qWait(3 * Settle);
	check(inDialog && opened.count() == 1 && opened.first().startsWith("Name"), "a dialog from a menu reads only the dialog", opened.join(" / "));

	for (const QString & command : {QString("Arrange Parts"), QString("PCB Report"), QString("Make a Part")}) {
		menu = openMenu(command);
		if (menu == nullptr) continue;
		readings.clear();
		QTimer::singleShot(2 * Settle, []() {
			if (QWidget * dialog = QApplication::activeModalWidget()) QTest::keyClick(dialog, Qt::Key_Escape);
		});
		QTest::keyClick(menu, Qt::Key_Return);
		QTest::qWait(3 * Settle);
		QWidget * after = QApplication::focusWidget();
		check(after == before, "the keyboard goes back after " + command, after != nullptr ? after->metaObject()->className() : "nowhere");
		if (after != before) before->setFocus();
	}

	menu = openMenu("Make a Part");
	readings.clear();
	QTest::keyClick(menu, Qt::Key_Escape);
	if (QApplication::focusWidget() == qobject_cast<QMainWindow *>(tabs->window())->menuBar()) QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
	QTest::qWait(2 * Settle);
	check(QApplication::focusWidget() == before && !readings.isEmpty() && readings.last().contains("A7"), "leaving the menus reads the hole", readings.join(" / "));
}

static void testCode()
{
	while (tabs->currentIndex() != 4) press(Qt::Key_Tab, Qt::ControlModifier);
	auto * editor = qobject_cast<QTextEdit *>(QApplication::focusWidget());
	check(editor != nullptr && !editor->isReadOnly(), "the Code tab goes straight to the editor");
	if (editor == nullptr) return;

	QTest::keyClicks(editor, "int one;");
	QTest::keyClick(editor, Qt::Key_Return);
	QTest::keyClicks(editor, "int two;");
	QAccessibleInterface * item = QAccessible::queryAccessibleInterface(editor);
	QAccessibleTextInterface * text = item->textInterface();
	check(text != nullptr && item->state().editable && item->state().focused, "a screen reader can use it as an editor");
	if (text == nullptr) return;
	auto line = [text]() {
		int start = 0, end = 0;
		return text->textAtOffset(text->cursorPosition(), QAccessible::LineBoundary, &start, &end).trimmed();
	};
	check(line() == "int two;", "the line with the cursor can be read", line());
	QTest::keyClick(editor, Qt::Key_Up);
	check(line() == "int one;", "Up moves to the line above", line());

	readings.clear();
	press(Qt::Key_F6);
	check(QApplication::focusWidget() != editor && !readings.isEmpty(), "F6 leaves the editor", readings.join(" / "));
}

/** Without a screen reader, everything must stay as it was for people who use the picture. */
static void testVisual()
{
	for (int i = 0; i < tabs->count(); i++) {
		press(Qt::Key_Tab, Qt::ControlModifier);
		const QString name = tabs->tabText(tabs->currentIndex()).trimmed();
		bool open = false;
		Q_FOREACH (QDockWidget * dock, tabs->window()->findChildren<QDockWidget *>()) {
			if (dock->objectName() == "Breadboard Grid" || dock->objectName() == "Circuit List") open = open || dock->isVisible();
		}
		check(!open, "no screen reader: no list or grid opens in " + name);
		if (name != "Breadboard" && name != "Schematic" && name != "PCB") continue;
		QWidget * focused = QApplication::focusWidget();
		check(qobject_cast<QGraphicsView *>(focused) != nullptr, "no screen reader: the keyboard goes to the picture in " + name, focused == nullptr ? "nothing" : focused->metaObject()->className());
		check(tabs->window()->windowTitle().contains(name), "no screen reader: the title has the name of the view", tabs->window()->windowTitle());
	}
}

/** Qt tells nothing until a screen reader has asked about a window, so ask. */
static void startReading()
{
#ifdef Q_OS_WIN
	static constexpr LPARAM RootObject = -25;		// UiaRootObjectId
	SendMessageW(HWND(tabs->window()->winId()), WM_GETOBJECT, 0, RootObject);
#endif
}

enum Output { Both, Words, Tones };		// as in the settings

static void use(Output output)
{
	QSettings().setValue("breadboardGrid/changeOutput", int(output));
	readings.clear();
	beeps.clear();
}

/** Opens it as the menu of examples does, in a window of its own. */
static bool openExample(const QString & name)
{
	QWidget * before = tabs->window();
	QAction action;
	action.setData(QCoreApplication::applicationDirPath() + "/../sketches/core/Simulator/EN/" + name);
	QObject::connect(&action, SIGNAL(triggered()), before, SLOT(openRecentOrExampleFile()));
	action.trigger();
	QTest::qWait(StartTime);
	QTabWidget * opened = nullptr;
	Q_FOREACH (QWidget * window, QApplication::topLevelWidgets()) {
		if (window != before && window->isVisible() && window->windowTitle().contains(name.section('/', -1).section('.', 0, 0))) opened = window->findChild<QTabWidget *>("sketch_tabs");
	}
	if (opened == nullptr) return false;
	tabs = opened;
	tabs->window()->activateWindow();
	QTest::qWait(Settle);
	startReading();
	if (tabs->currentIndex() == 1) press(Qt::Key_Tab, Qt::ControlModifier);		// so that it is entered
	for (int i = 0; i < tabs->count() && tabs->currentIndex() != 1; i++) press(Qt::Key_Tab, Qt::ControlModifier);
	return tabs->currentIndex() == 1;
}

/** What is said and beeped while a run plays, after the message that it starts. */
static QStringList listenToRun(Output output)
{
	use(output);
	press(Qt::Key_X, Qt::ShiftModifier);
	for (int i = 0; i < 40 && !readings.join(' ').contains("Running over time"); i++) QTest::qWait(Settle);
	check(readings.join(' ').contains("Running over time"), "a run over time starts", readings.join(" / "));
	readings.clear();
	beeps.clear();
	QTest::qWait(PlayTime);
	return readings;
}

static void testWording()
{
	using Change = SimulatorReader::Change;
	QList<Change> changes { { 1, Change::Cause, "S1 is pressed" } };
	for (int i = 1; i <= 10; i++) changes << Change { 10 + i, Change::On, "LED" + QString::number(i) } << Change { 30 + i, i == 4 ? Change::Off : Change::On, "M" + QString::number(i) };
	changes << Change { 50, Change::Warning, "Warning: R1 would overheat" };
	const QString text = SimulatorReader::inWords(changes);
	check(text.startsWith("Warning: R1 would overheat. S1 is pressed. LED1, M1, LED2,") && text.endsWith("LED10 and M10 on. M4 off."), "20 parts are said as one list", text);
	check(SimulatorReader::inWords({ { 1, Change::On, "LED3" } }) == "LED3 on.", "one part is short", SimulatorReader::inWords({ { 1, Change::On, "LED3" } }));
	check(SimulatorReader::inWords({}).isEmpty(), "nothing is said for no change");
}

static void testFlasher()
{
	const bool flasher = openExample("trans/flipflop_led_flashing_circuit.fzz");
	check(flasher, "the flasher opens");
	if (!flasher) return;
	static const QRegularExpression brief("^message: (Warning: [^.]+\\. ?)*(LED[12]( and LED[12])? (on|off)\\. ?)*(\\d+ left out\\.)?$");
	const auto isBrief = [](const QStringList & all) {
		return !all.isEmpty() && std::all_of(all.begin(), all.end(), [](const QString & text) { return brief.match(text).hasMatch(); });
	};

	QStringList said = listenToRun(Words);
	check(isBrief(said) && said.join(' ').contains(QRegularExpression("LED[12] (on|off)")), "words: LEDs are named, and nothing more", said.join(" / "));
	check(said.join(' ').count("Warning: C1") <= 1 && !said.join(' ').contains("no longer"), "a warning is said once in a run", said.join(" / "));
	check(beeps.empty(), "words: no beeps", QString::number(beeps.size()));
	press(Qt::Key_J);
	check(readings.count() == 1 && (readings.first().contains(" on.") || readings.first().contains(" off.")), "words: J says what happens", readings.join(" / "));
	press(Qt::Key_X);

	said = listenToRun(Tones);
	check(!said.join(' ').contains("LED"), "tones: LEDs are not named", said.join(" / "));
	check(!beeps.empty() && std::all_of(beeps.begin(), beeps.end(), [](const Accessibility::Beeps & b) { return b.count == 1; }), "tones: LEDs beep once");
	beeps.clear();
	press(Qt::Key_J);
	check(readings.count() == 1 && !beeps.empty() && !readings.first().contains(" on."), "tones: J beeps, and gives the time", readings.join(" / "));
	press(Qt::Key_X);

	said = listenToRun(Both);
	check(isBrief(said) && !beeps.empty(), "both: LEDs are named and beep", said.join(" / "));
	press(Qt::Key_X);
}

static void placeMotor(const QString & first, const QString & second)
{
	pressAndThen(Qt::Key_P, Qt::NoModifier, []() {
		QTest::keyClicks(QApplication::focusWidget(), "dc motor");
		QTest::qWait(SearchTime);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
	});
	press(Qt::Key_B);
	goTo(first);
	press(Qt::Key_Return);
	goTo(second);
	press(Qt::Key_Return);
	if (readings.join(' ').contains("Warning")) press(Qt::Key_Return);
	check(readings.join(' ').contains("Placed"), "a motor is placed", readings.join(" / "));
}

static void testMotors()
{
	// pulses of 5 volts, between rail X and rail W
	const bool pulses = openExample("trans/oscilloscope_pulse_test.fzz");
	check(pulses, "the pulses open");
	if (!pulses) return;
	placeMotor("X57", "W57");
	placeMotor("X58", "W58");
	QStringList said = listenToRun(Words);
	const QString all = said.join(" / ");
	check(all.contains(QRegularExpression("M[12] and M[12] (on|off)")), "words: motors that start together are said together", all);
	check(all.contains(" left out."), "words: it says that changes were too fast to say", all);
	check(said.count() <= PlayTime / 1000 + 1, "words: the speech does not pile up", all);
	check(beeps.empty(), "words: motors do not beep");
	press(Qt::Key_X);

	said = listenToRun(Tones);
	check(!said.join(' ').contains(QRegularExpression("M[12]")), "tones: motors are not named", said.join(" / "));
	check(!beeps.empty() && beeps.front().count == 2, "tones: motors beep twice");
	press(Qt::Key_X);

	// the first step after the start: J and the summary follow motors too
	listenToRun(Words);
	QStringList switches;
	for (int i = 0; i < 4; i++) {
		press(Qt::Key_J, Qt::ShiftModifier);
		switches << readings;
	}
	check(switches.join(' ').contains(QRegularExpression("M1 and M2 (on|off)")), "J follows motors", switches.join(" / "));
	press(Qt::Key_X);
}

static void testSettings()
{
	QSettings settings;
	const auto from = [&settings](bool tones, bool words) {
		settings.remove("breadboardGrid/changeOutput");
		settings.setValue("breadboardGrid/ledTones", tones);
		settings.setValue("breadboardGrid/speakDuringRun", words);
		return int(SpeechSettings::changeOutput());
	};
	check(from(true, true) == Both && from(false, true) == Words && from(true, false) == Tones, "earlier choices are kept");
}

[[noreturn]] static void finish(int code)
{
	out << (code == 0 ? "PASSED\n" : QString("%1 FAILED\n").arg(failures));
	out.flush();
	fflush(stdout);
#ifdef Q_OS_WIN
	// leave at once: saving questions would wait for an answer
	TerminateProcess(GetCurrentProcess(), UINT(code));
#endif
	_exit(code);
}

static void run()
{
	Q_FOREACH (QWidget * window, QApplication::topLevelWidgets()) {
		if (qobject_cast<MainWindow *>(window) != nullptr && window->isVisible()) tabs = window->findChild<QTabWidget *>("sketch_tabs");
	}
	check(tabs != nullptr, "Fritzing opens");
	if (tabs == nullptr) finish(1);
	tabs->window()->activateWindow();
	QTest::qWait(Settle);
	startReading();
	check(QAccessible::isActive(), "Fritzing tells screen readers what happens");
	QAccessible::installUpdateHandler(listen);
	for (int i = 0; i < tabs->count() && tabs->currentIndex() != 1; i++) press(Qt::Key_Tab, Qt::ControlModifier);

	if (onlySimulator) {
		Accessibility::recordBeeps(&beeps);
		testWording();
		testSettings();
		testFlasher();
		testMotors();
		finish(failures == 0 ? 0 : 1);
	}
	if (!Accessibility::screenReaderRunning()) {
		testVisual();
		finish(failures == 0 ? 0 : 1);
	}
	testGrid();
	testTabs();
	testAreas();
	testChooser();
	testReturn();
	testWelcome();
	placeTimer();
	testSchematic();
	testPcb();
	testMenu();
	testCode();
	finish(failures == 0 ? 0 : 1);
}

#ifdef Q_OS_WIN
/**
 * Starts this program again on a desktop of its own, away from the user's keys
 * and screen reader.
 */
static HANDLE startHidden(const QString & program, const QString & mode, HDESK & desktop)
{
	const std::wstring name = L"FritzingSpeechTest" + mode.mid(2).toStdWString();
	desktop = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
	if (desktop == nullptr) return nullptr;
	std::wstring where = L"WinSta0\\" + name;
	std::wstring command = L"\"" + program.toStdWString() + L"\" " + mode.toStdWString();
	STARTUPINFOW start {};
	start.cb = sizeof(start);
	start.lpDesktop = where.data();
	start.dwFlags = STARTF_USESTDHANDLES;
	start.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
	start.hStdError = GetStdHandle(STD_ERROR_HANDLE);
	SetHandleInformation(start.hStdOutput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
	SetHandleInformation(start.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
	PROCESS_INFORMATION process {};
	if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &start, &process)) return nullptr;
	CloseHandle(process.hThread);
	return process.hProcess;
}

/** All at the same time: with a screen reader, without, and the simulator. */
static int runHidden(const QString & program)
{
	static constexpr DWORD Longest = 90000;
	const QStringList modes { "--here", "--visual", "--simulator" };
	static constexpr int Runs = 3;
	HDESK desktops[Runs] {};
	HANDLE runs[Runs] {};
	for (int i = 0; i < Runs; i++) runs[i] = startHidden(program, modes.at(i), desktops[i]);
	int result = 0;
	for (int i = 0; i < Runs; i++) {
		DWORD code = 2;
		if (runs[i] == nullptr) out << "FAILED  could not start " << modes.at(i) << "\n";
		else if (WaitForSingleObject(runs[i], Longest) == WAIT_TIMEOUT) {
			out << "FAILED  took too long: " << modes.at(i) << "\n";
			TerminateProcess(runs[i], 2);
		}
		else GetExitCodeProcess(runs[i], &code);
		if (code != 0) result = int(code);
		if (desktops[i] != nullptr) CloseDesktop(desktops[i]);
	}
	out << (result == 0 ? "ALL PASSED\n" : "NOT ALL PASSED\n");
	return result;
}
#endif

int main(int argc, char ** argv)
{
	bool screenReader = true;
#ifdef Q_OS_WIN
	const bool visual = argc > 1 && qstrcmp(argv[1], "--visual") == 0;
	onlySimulator = argc > 1 && qstrcmp(argv[1], "--simulator") == 0;
	if (!visual && !onlySimulator && (argc < 2 || qstrcmp(argv[1], "--here") != 0)) {
		wchar_t path[MAX_PATH];
		GetModuleFileNameW(nullptr, path, MAX_PATH);
		return runHidden(QString::fromWCharArray(path));
	}
	screenReader = !visual;
	argc = 1;
	qputenv("QT_QPA_PLATFORM", "windows:darkmode=0");
#endif
	// settings and parts of its own, not the user's
	QTemporaryDir settings;
	QStandardPaths::setTestModeEnabled(true);
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
	Accessibility::pretendScreenReader(screenReader);

	auto * app = new FApplication(argc, argv);
	app->init();
	QFile recent(settings.filePath(RecentName));
	recent.open(QIODevice::WriteOnly);
	recent.close();
	QStringList files { recent.fileName() };
	Q_FOREACH (const QString & name, QStringList({"second.fzz", "third.fzz"})) {
		QFile file(settings.filePath(name));
		file.open(QIODevice::WriteOnly);
		files << file.fileName();
	}
	QSettings().setValue("recentFileList", files);
	if (app->startup() != 0) return 2;
	QTimer::singleShot(StartTime, run);
	return app->exec();
}
