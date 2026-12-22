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

#include "focusoutline.h"

#include "controlnames.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QTabBar>

static constexpr int LineWidth = 2;			// of each of the two lines
static constexpr int FollowInterval = 100;	// ms

namespace {

class OutlineFrame : public QWidget
{
public:
	explicit OutlineFrame(QWidget * window) : QWidget(window)
	{
		setAttribute(Qt::WA_TransparentForMouseEvents);
		setAttribute(Qt::WA_NoSystemBackground);
		setFocusPolicy(Qt::NoFocus);
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		// a black and a white line, so that it shows on any background
		QPainter painter(this);
		painter.fillRect(rect(), Qt::white);
		painter.fillRect(rect().adjusted(LineWidth, LineWidth, -LineWidth, -LineWidth), Qt::black);
	}

	void resizeEvent(QResizeEvent *) override
	{
		// cut out the middle, so that the widget below is not covered
		const int width = 2 * LineWidth;
		setMask(QRegion(rect()) - QRegion(rect().adjusted(width, width, -width, -width)));
	}
};

}

void FocusOutline::install()
{
	static QPointer<FocusOutline> instance;
	if (instance == nullptr) instance = new FocusOutline(qApp);
}

FocusOutline::FocusOutline(QObject * parent) : QObject(parent)
{
	// follows scrolling, resizing and changes of the current item
	m_timer.setInterval(FollowInterval);
	connect(&m_timer, &QTimer::timeout, this, &FocusOutline::updateFrame);
	connect(qApp, &QApplication::focusChanged, this, &FocusOutline::updateFrame);
	qApp->installEventFilter(this);
}

bool FocusOutline::movesFocus(const QKeyEvent * event)
{
	switch (event->key()) {
	case Qt::Key_Tab:
	case Qt::Key_Backtab: {
		// in the code editor, Tab is typing
		const bool typing = event->modifiers() == Qt::NoModifier && QApplication::focusWidget() != nullptr
			&& QApplication::focusWidget()->inherits("QTextEdit");
		return !typing;
	}
	case Qt::Key_F6:
		return true;
	case Qt::Key_B:
		// opens the breadboard grid
		return (event->modifiers() & Qt::ControlModifier) && (event->modifiers() & Qt::ShiftModifier);
	case Qt::Key_Left:
	case Qt::Key_Right:
	case Qt::Key_Up:
	case Qt::Key_Down:
	case Qt::Key_Home:
	case Qt::Key_End:
		// elsewhere these keys move parts, or the cursor in text
		return qobject_cast<QAbstractItemView *>(QApplication::focusWidget()) != nullptr
			|| qobject_cast<QTabBar *>(QApplication::focusWidget()) != nullptr;
	default:
		return false;
	}
}

bool FocusOutline::eventFilter(QObject * object, QEvent * event)
{
	switch (event->type()) {
	case QEvent::ShortcutOverride:		// also sent for keys that turn out to be shortcuts
	case QEvent::KeyPress:
		if (movesFocus(static_cast<QKeyEvent *>(event))) setActive(true);
		break;
	case QEvent::Show:
		// buttons that only have a picture; also found without moving to them
		if (auto * button = qobject_cast<QAbstractButton *>(object)) Accessibility::ensureControlName(button);
		break;
	case QEvent::FocusIn:
		// before the screen reader is told about the focus
		if (auto * widget = qobject_cast<QWidget *>(object)) Accessibility::ensureControlName(widget);
		break;
	case QEvent::MouseButtonPress:
		setActive(false);
		break;
	default:
		break;
	}
	return QObject::eventFilter(object, event);
}

void FocusOutline::setActive(bool active)
{
	if (m_active == active) return;
	m_active = active;
	if (active) {
		m_timer.start();
		return;
	}
	m_timer.stop();
	if (m_frame != nullptr) m_frame->hide();
}

QRect FocusOutline::focusRect(QWidget * widget)
{
	if (auto * view = qobject_cast<QAbstractItemView *>(widget)) {
		const QRect item = view->visualRect(view->currentIndex()) & view->viewport()->rect();
		if (!item.isEmpty()) return QRect(view->viewport()->mapTo(view, item.topLeft()), item.size());
	}
	else if (auto * tabs = qobject_cast<QTabBar *>(widget)) {
		const QRect tab = tabs->tabRect(tabs->currentIndex()) & tabs->rect();
		if (!tab.isEmpty()) return tab;
	}
	return widget->rect();
}

void FocusOutline::updateFrame()
{
	QWidget * widget = QApplication::focusWidget();
	if (!m_active || widget == nullptr || !widget->isVisible() || widget->window() == widget
		|| widget->window()->windowType() == Qt::Popup) {
		if (m_frame != nullptr) m_frame->hide();
		return;
	}

	QWidget * window = widget->window();
	if (m_frame == nullptr || m_frame->parentWidget() != window) {
		delete m_frame;
		m_frame = new OutlineFrame(window);
	}

	QRect rect = focusRect(widget);
	rect.moveTopLeft(widget->mapTo(window, rect.topLeft()));
	rect = rect.adjusted(-LineWidth, -LineWidth, LineWidth, LineWidth) & window->rect();
	if (m_frame->geometry() != rect) m_frame->setGeometry(rect);
	if (!m_frame->isVisible()) m_frame->show();
	m_frame->raise();
}
