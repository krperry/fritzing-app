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

#include "announce.h"

#include <QApplication>

#include <optional>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

static std::optional<bool> pretending;

void Accessibility::pretendScreenReader(bool running) { pretending = running; }

bool Accessibility::screenReaderRunning()
{
	if (pretending.has_value()) return *pretending;
#ifdef Q_OS_WIN
	// QAccessible::isActive() is no use here: it is also true when other
	// programs, such as password managers, look at the window.
	BOOL running = FALSE;
	return SystemParametersInfoW(SPI_GETSCREENREADER, 0, &running, 0) && running;
#else
	return false;
#endif
}

namespace {

class FocusWatcher : public QObject
{
public:
	FocusWatcher(QWidget * widget, const std::function<void()> & undo) : QObject(widget), m_undo(undo)
	{
		setObjectName("focusWatcher");
		widget->installEventFilter(this);
	}

	bool eventFilter(QObject * object, QEvent * event) override
	{
		if (event->type() == QEvent::FocusOut) finish();
		return QObject::eventFilter(object, event);
	}

	void finish()
	{
		parent()->removeEventFilter(this);
		setObjectName(QString());
		m_undo();
		deleteLater();
	}

private:
	std::function<void()> m_undo;
};

}

void Accessibility::untilFocusLeaves(QWidget * widget, const std::function<void()> & undo)
{
	if (QObject * old = widget->findChild<QObject *>("focusWatcher", Qt::FindDirectChildrenOnly)) static_cast<FocusWatcher *>(old)->finish();
	new FocusWatcher(widget, undo);
}

void Accessibility::readOnlyFocus(QDialog * dialog)
{
	// NVDA collects the text only if the dialog has no description. This one
	// is a word joiner, which has no sound, no width and no braille.
	dialog->setAccessibleDescription(QString(QChar(0x2060)));
}

void Accessibility::makeNew(QWidget * widget)
{
	if (widget == nullptr) return;
	if (QAccessibleInterface * old = QAccessible::queryAccessibleInterface(widget)) QAccessible::deleteAccessibleInterface(QAccessible::uniqueId(old));
}

void Accessibility::readAs(QWidget * widget, const QString & name)
{
	untilFocusLeaves(widget, []() { });		// ends an earlier name first
	const QString usual = widget->accessibleName();
	untilFocusLeaves(widget, [widget, usual]() { widget->setAccessibleName(usual); });
	widget->setAccessibleName(name);
}

QAccessible::UpdateHandler Accessibility::QuietFocusMove::s_previous = nullptr;
int Accessibility::QuietFocusMove::s_depth = 0;
QList<QPair<QPointer<QWidget>, QString>> Accessibility::QuietFocusMove::s_messages;

Accessibility::QuietFocusMove::QuietFocusMove()
{
	if (++s_depth > 1) return;
	s_messages.clear();
	s_previous = QAccessible::installUpdateHandler(&QuietFocusMove::filter);
}

Accessibility::QuietFocusMove::~QuietFocusMove()
{
	if (--s_depth > 0) return;
	QAccessible::installUpdateHandler(s_previous);
	QWidget * widget = m_cancelled ? nullptr : QApplication::focusWidget();
	if (widget != nullptr) {
		QAccessibleEvent event(widget, QAccessible::Focus);
		QAccessible::updateAccessibility(&event);
	}
	const auto messages = s_messages;
	s_messages.clear();
	for (const auto & message : messages) announce(message.first, message.second);
}

void Accessibility::QuietFocusMove::filter(QAccessibleEvent * event)
{
	switch (event->type()) {
	case QAccessible::Focus:
	case QAccessible::Selection:
	case QAccessible::SelectionAdd:
	case QAccessible::SelectionRemove:
	case QAccessible::SelectionWithin:
	case QAccessible::NameChanged:		// the focus event at the end reads the new name
	case QAccessible::DescriptionChanged:
	case QAccessible::ValueChanged:
		return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
	case QAccessible::Announcement:
		s_messages.append({qobject_cast<QWidget *>(event->object()), static_cast<QAccessibleAnnouncementEvent *>(event)->message()});
		return;
#endif
	default:
		break;
	}
	// without a handler, Qt passes the event on to the system
	QAccessible::installUpdateHandler(s_previous);
	QAccessible::updateAccessibility(event);
	QAccessible::installUpdateHandler(&QuietFocusMove::filter);
}
