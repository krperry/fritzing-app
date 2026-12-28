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

#include "circuittextdialog.h"

#include "announce.h"

#include "utils/folderutils.h"

#include <QDialogButtonBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

CircuitTextDialog::CircuitTextDialog(const QString & title, const QString & fileName, const std::function<QString(const QString &)> & makeText,
									 bool hasDescription, QWidget * parent)
	: QDialog(parent), m_fileName(fileName)
{
	setWindowTitle(title);
	Accessibility::readOnlyFocus(this);
	resize(640, 520);
	auto * layout = new QVBoxLayout(this);

	if (hasDescription) {
		auto * label = new QLabel(tr("&Describe the project in your own words (optional):"), this);
		m_description = new QLineEdit(this);
		label->setBuddy(m_description);
		layout->addWidget(label);
		layout->addWidget(m_description);
	}

	m_text = new QPlainTextEdit(makeText(QString()), this);
	m_text->setAccessibleName(title);
	m_text->setReadOnly(true);
	m_text->setTabChangesFocus(true);
	m_text->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
	layout->addWidget(m_text, 1);

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, this);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &CircuitTextDialog::save);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	if (m_description != nullptr) {
		connect(m_description, &QLineEdit::textChanged, this, [this, makeText](const QString & text) { m_text->setPlainText(makeText(text)); });
		m_description->setFocus();
	}
	else {
		m_text->setFocus();
	}
}

void CircuitTextDialog::save()
{
	const QString path = FolderUtils::getSaveFileName(this, windowTitle(), FolderUtils::openSaveFolder() + "/" + m_fileName, tr("Text file (*.txt)"));
	if (path.isEmpty()) return;

	QFile file(path);
	const QByteArray text = m_text->toPlainText().toUtf8();
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(text) != text.size() || !file.flush()) {
		QMessageBox::warning(this, windowTitle(), tr("The file could not be saved: %1").arg(file.errorString()));
		return;
	}
	m_savedFile = path;
	accept();
}
