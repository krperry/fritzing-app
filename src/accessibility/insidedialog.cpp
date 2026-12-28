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

#include "insidedialog.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPainter>
#include <QPushButton>

static constexpr int Border = 2;
static constexpr int TitlePadding = 6;
static constexpr int EdgeGap = 8;		// from the edge of the window around it

InsideDialog::InsideDialog(const QString & title, QWidget * parent) : QDialog(parent->window())
{
	// Now, not when shown: a control in here can take the focus before that.
	m_returnTo = QApplication::focusWidget();
	setWindowFlags(Qt::Widget);
	setWindowTitle(title);
	setAccessibleName(title);		// a window title is only read for a real window
	setAutoFillBackground(true);
	setContentsMargins(Border, fontMetrics().height() + 2 * TitlePadding, Border, Border);
}

void InsideDialog::place()
{
	const QSize most = parentWidget()->size() - QSize(2 * EdgeGap, 2 * EdgeGap);
	resize(size().expandedTo(sizeHint()).boundedTo(most));
	move((parentWidget()->width() - width()) / 2, (parentWidget()->height() - height()) / 2);
}

void InsideDialog::setVisible(bool visible)
{
	if (visible == isVisible()) return;
	if (!visible) {
		qApp->removeEventFilter(this);
		QDialog::setVisible(false);
		return;
	}
	QWidget * first = focusWidget();
	place();
	QDialog::setVisible(true);
	raise();
	(first != nullptr ? first : this)->setFocus(Qt::OtherFocusReason);
	qApp->installEventFilter(this);
}

void InsideDialog::done(int result)
{
	if (m_quiet == nullptr) m_quiet = std::make_unique<Accessibility::QuietFocusMove>();
	// before hiding, or Qt moves the focus to whatever is next in the window
	if (m_returnTo != nullptr) m_returnTo->setFocus(Qt::OtherFocusReason);
	QDialog::done(result);
}

void InsideDialog::keyPressEvent(QKeyEvent * event)
{
	// Qt forgets which button is the default one if the dialog is not a window
	if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
		auto * buttons = findChild<QDialogButtonBox *>();
		QPushButton * ok = (buttons != nullptr) ? buttons->button(QDialogButtonBox::Ok) : nullptr;
		if (ok != nullptr && ok->isEnabled()) ok->click();
		return;
	}
	QDialog::keyPressEvent(event);
}

bool InsideDialog::focusNextPrevChild(bool next)
{
	// Tab goes around in here, instead of on through the rest of the window
	QWidget * start = QApplication::focusWidget();
	if (start == nullptr || !isOurs(start)) start = this;
	auto step = [next](QWidget * widget) { return next ? widget->nextInFocusChain() : widget->previousInFocusChain(); };
	for (QWidget * widget = step(start); widget != start; widget = step(widget)) {
		if (widget == this || !isOurs(widget) || !widget->isVisible() || !widget->isEnabled()) continue;
		if ((widget->focusPolicy() & Qt::TabFocus) != Qt::TabFocus || widget->focusProxy() != nullptr) continue;
		widget->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
		return true;
	}
	return false;
}

bool InsideDialog::isOurs(QObject * object) const
{
	for (; object != nullptr; object = object->parent()) {
		if (object == this) return true;
	}
	return false;
}

bool InsideDialog::eventFilter(QObject * object, QEvent * event)
{
	switch (event->type()) {
	case QEvent::Close:
		// closing the window around it would destroy it while it is in use
		if (object != parentWidget()) break;
		event->ignore();
		return true;
	case QEvent::Shortcut:
		if (!isOurs(object)) return true;
		break;
	case QEvent::KeyPress:
	case QEvent::KeyRelease:
	case QEvent::ShortcutOverride:
	case QEvent::MouseButtonPress:
	case QEvent::MouseButtonRelease:
	case QEvent::MouseButtonDblClick:
	case QEvent::Wheel:
	case QEvent::ContextMenu:
	case QEvent::DragEnter: {
		auto * widget = qobject_cast<QWidget *>(object);
		if (widget == nullptr || widget->window() != window() || isOurs(widget)) break;
		event->ignore();
		return true;
	}
	default:
		break;
	}
	return QDialog::eventFilter(object, event);
}

void InsideDialog::paintEvent(QPaintEvent * event)
{
	QDialog::paintEvent(event);
	QPainter painter(this);
	const QRect title(0, 0, width(), contentsMargins().top());
	painter.fillRect(title, palette().highlight());
	painter.setPen(palette().color(QPalette::HighlightedText));
	painter.drawText(title.adjusted(TitlePadding + Border, 0, -TitlePadding, 0), Qt::AlignVCenter | Qt::AlignLeft, windowTitle());
	painter.setPen(QPen(palette().color(QPalette::Highlight), Border));
	painter.drawRect(rect().adjusted(Border / 2, Border / 2, -Border / 2, -Border / 2));
}
