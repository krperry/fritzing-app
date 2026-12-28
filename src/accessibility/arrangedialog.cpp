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

#include "arrangedialog.h"

#include "announce.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QRadioButton>
#include <QVBoxLayout>

static constexpr double SmallestSide = 5;		// millimeters
static constexpr double LargestSide = 500;

ArrangeDialog::ArrangeDialog(const QString & title, const QString & text, const QSizeF & now, const QStringList & parts, bool canLeave, QWidget * parent) : QDialog(parent), m_now(now)
{
	setWindowTitle(title);
	auto * layout = new QVBoxLayout(this);
	auto * label = new QLabel(text);
	label->setWordWrap(true);
	layout->addWidget(label);

	auto addChoice = [&](const QString & name) {
		auto * button = new QRadioButton(name);
		layout->addWidget(button);
		return button;
	};
	m_smallest = addChoice(tr("Make the board as &small as possible"));
	m_same = addChoice(tr("&Keep the board %1 by %2 millimeters").arg(QString::number(now.width(), 'f', 1), QString::number(now.height(), 'f', 1)));
	m_chosen = addChoice(tr("&Choose the size of the board"));

	auto addSide = [&](double value, const QString & name) {
		auto * box = new QDoubleSpinBox;
		box->setDecimals(1);
		box->setRange(SmallestSide, LargestSide);
		box->setValue(value);
		box->setAccessibleName(name);
		box->setEnabled(false);
		connect(m_chosen, &QRadioButton::toggled, box, &QWidget::setEnabled);
		return box;
	};
	m_width = addSide(now.width(), tr("Board width in millimeters"));
	m_height = addSide(now.height(), tr("Board height in millimeters"));
	auto * form = new QFormLayout;
	form->addRow(tr("Board &width in millimeters:"), m_width);
	form->addRow(tr("Board &height in millimeters:"), m_height);
	layout->addLayout(form);

	if (canLeave) m_leave = addChoice(tr("&Leave the parts and the board as they are"));

	auto * edgeLabel = new QLabel(tr("Parts that belong at an &edge of the board:"));
	layout->addWidget(edgeLabel);
	m_edgeParts = new QListWidget;
	m_edgeParts->setAccessibleName(tr("Parts that belong at an edge of the board"));
	m_edgeParts->setAccessibleDescription(tr("Press Space to check a part, such as a light sensor or a socket"));
	Q_FOREACH (const QString & part, parts) {
		auto * item = new QListWidgetItem(part, m_edgeParts);
		item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Unchecked);
	}
	if (!parts.isEmpty()) m_edgeParts->setCurrentRow(0);
	edgeLabel->setBuddy(m_edgeParts);
	layout->addWidget(m_edgeParts);
	if (m_leave != nullptr) connect(m_leave, &QRadioButton::toggled, m_edgeParts, &QWidget::setDisabled);

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	layout->addWidget(buttons);

	m_smallest->setChecked(true);
	Accessibility::readOnlyFocus(this);
	m_smallest->setAccessibleDescription(text);		// the focus starts here, so the question is read
	m_smallest->setFocus();
}

bool ArrangeDialog::leaveParts() const
{
	return m_leave != nullptr && m_leave->isChecked();
}

QSizeF ArrangeDialog::boardSize() const
{
	if (m_same->isChecked()) return m_now;
	if (m_chosen->isChecked()) return QSizeF(m_width->value(), m_height->value());
	return QSizeF();
}

QList<int> ArrangeDialog::edgeParts() const
{
	QList<int> result;
	for (int i = 0; i < m_edgeParts->count(); i++) if (m_edgeParts->item(i)->checkState() == Qt::Checked) result << i;
	return result;
}

void ArrangeDialog::setEdgeParts(const QList<int> & parts)
{
	Q_FOREACH (int i, parts) m_edgeParts->item(i)->setCheckState(Qt::Checked);
}
