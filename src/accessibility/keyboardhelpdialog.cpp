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

#include "keyboardhelpdialog.h"

#include "announce.h"

#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

KeyboardHelpDialog::KeyboardHelpDialog(const QString & title, const QString & path, QWidget * parent) : QDialog(parent)
{
	setWindowTitle(title);
	Accessibility::readOnlyFocus(this);
	resize(860, 560);
	auto * layout = new QVBoxLayout(this);
	auto * columns = new QHBoxLayout();
	layout->addLayout(columns, 1);

	auto * left = new QVBoxLayout();
	columns->addLayout(left, 1);
	auto * label = new QLabel(tr("&Topics:"), this);
	left->addWidget(label);
	m_list = new QListWidget(this);
	m_list->setAccessibleName(tr("Topics"));
	m_list->setAccessibleDescription(tr("Press Enter to read a topic"));
	label->setBuddy(m_list);
	left->addWidget(m_list, 1);

	m_text = new QPlainTextEdit(this);
	m_text->setReadOnly(true);
	m_text->setTabChangesFocus(true);
	m_text->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
	columns->addWidget(m_text, 2);

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	buttons->button(QDialogButtonBox::Close)->setAutoDefault(false);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QFile file(path);
	if (file.open(QIODevice::ReadOnly)) m_topics = readTopics(QString::fromUtf8(file.readAll()));
	for (const Topic & topic : m_topics) m_list->addItem(topic.title);
	connect(m_list, &QListWidget::currentRowChanged, this, &KeyboardHelpDialog::showTopic);
	m_list->installEventFilter(this);
	m_list->setCurrentRow(0);
	m_list->setFocus();
}

void KeyboardHelpDialog::present()
{
	show();
	raise();
	activateWindow();
}

void KeyboardHelpDialog::showTopic(int row)
{
	if (row < 0 || row >= m_topics.count()) return;
	m_text->setPlainText(m_topics.at(row).text);
	m_text->setAccessibleName(m_topics.at(row).title);
}

bool KeyboardHelpDialog::eventFilter(QObject * object, QEvent * event)
{
	if (object == m_list && event->type() == QEvent::KeyPress) {
		const int key = static_cast<QKeyEvent *>(event)->key();
		if (key == Qt::Key_Return || key == Qt::Key_Enter) {
			m_text->setFocus(Qt::OtherFocusReason);
			return true;
		}
	}
	return QDialog::eventFilter(object, event);
}

QList<KeyboardHelpDialog::Topic> KeyboardHelpDialog::readTopics(const QString & markdown)
{
	static const QRegularExpression Heading("^#+ +(.+)$"), Item("^\\s*([-*]|\\d+\\.) ");
	QList<Topic> topics;
	bool joins = false;		// the next line goes on with the paragraph or list item before it
	const QStringList lines = markdown.split('\n');
	for (QString line : lines) {
		if (line.endsWith('\r')) line.chop(1);
		const auto heading = Heading.match(line);
		if (heading.hasMatch()) {
			topics << Topic { heading.captured(1), QString() };
			joins = false;
			continue;
		}
		if (topics.isEmpty()) continue;
		line.remove("**").remove('`');
		QString & text = topics.last().text;
		if (line.trimmed().isEmpty()) {
			if (!text.isEmpty()) text += "\n";
			joins = false;
		}
		else if (joins && !Item.match(line).hasMatch()) text += " " + line.trimmed();
		else {
			if (!text.isEmpty()) text += "\n";
			text += line;
			joins = true;
		}
	}
	for (Topic & topic : topics) topic.text = topic.text.trimmed();
	return topics;
}
