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

#include "partmakerdialog.h"

#include "announce.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

PartMakerDialog::PartMakerDialog(QWidget * parent) : QDialog(parent)
{
	setWindowTitle(tr("Make a Part"));
	Accessibility::readOnlyFocus(this);
	resize(640, 720);
	auto * layout = new QVBoxLayout(this);
	auto * form = new QFormLayout;
	layout->addLayout(form);

	auto add = [this, form](const QString & text, QWidget * field, const QString & help = QString()) {
		auto * label = new QLabel(text, this);
		label->setBuddy(field);
		form->addRow(label, field);
		QString name = text;
		name.remove('&');
		if (name.endsWith(':')) name.chop(1);
		field->setAccessibleName(name);
		field->setAccessibleDescription(help);
		field->setToolTip(help);
	};
	auto line = [this]() {
		auto * edit = new QLineEdit(this);
		connect(edit, &QLineEdit::textChanged, this, &PartMakerDialog::updateForm);
		return edit;
	};
	auto length = [this](double value, double smallest, double largest) {
		auto * box = new QDoubleSpinBox(this);
		box->setDecimals(2);
		box->setRange(smallest, largest);
		box->setSingleStep(0.1);
		box->setValue(value);
		connect(box, &QDoubleSpinBox::valueChanged, this, &PartMakerDialog::updateForm);
		return box;
	};
	auto text = [this](int lines) {
		auto * edit = new QPlainTextEdit(this);
		edit->setTabChangesFocus(true);
		edit->setMinimumHeight(edit->fontMetrics().lineSpacing() * lines + 12);
		return edit;
	};

	add(tr("&Name:"), m_title = line(), tr("What you will search for, such as Phototransistor TEPT4400"));
	add(tr("&Description:"), m_description = line(), tr("What it does. You can leave this empty."));
	add(tr("Search &words:"), m_tags = line(), tr("Other words to find it by, with commas between them. You can leave this empty."));
	add(tr("&Label:"), m_label = line(), tr("Letters that start its label, such as Q for Q1"));
	m_shape = new QComboBox(this);
	m_shape->addItem(tr("Round, with legs in one row"), int(PartMaker::Round));
	m_shape->addItem(tr("Rectangular, with legs in one row"), int(PartMaker::OneRow));
	m_shape->addItem(tr("Rectangular, with legs in two rows, like a chip"), int(PartMaker::TwoRows));
	connect(m_shape, &QComboBox::currentIndexChanged, this, &PartMakerDialog::updateForm);
	add(tr("&Shape:"), m_shape);
	m_pins = text(4);
	connect(m_pins, &QPlainTextEdit::textChanged, this, &PartMakerDialog::updateForm);
	add(tr("&Pins, one on each line:"), m_pins, tr("Type them in order, starting with pin 1. You can add a colon and a note, such as emitter: the longer leg."));
	add(tr("Distance &between legs, in millimeters:"), m_spacing = length(2.54, 0.5, 100), tr("From the middle of one leg to the middle of the next"));
	add(tr("Distance between the two &rows, in millimeters:"), m_rowSpacing = length(7.62, 0.5, 100), tr("From the middle of one row to the middle of the other"));
	add(tr("&Thickness of a leg, in millimeters:"), m_leg = length(0.6, 0.2, 5), tr("The widest it can be. Add the plus figure if the datasheet gives one: 0.5 plus 0.2 is 0.7."));
	add(tr("Body len&gth or diameter, in millimeters:"), m_length = length(5, 0.5, 200), tr("Measured along the row of legs"));
	add(tr("Body w&idth, in millimeters:"), m_width = length(5, 0.5, 200), tr("Measured across the row of legs"));
	m_report = text(9);
	m_report->setReadOnly(true);
	m_report->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
	add(tr("&What will be made:"), m_report, tr("Compare this with the datasheet"));

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	buttons->button(QDialogButtonBox::Ok)->setText(tr("&Make Part"));
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &PartMakerDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	updateForm();
	m_title->setFocus();
}

PartMaker PartMakerDialog::part() const
{
	PartMaker part;
	part.title = m_title->text();
	part.description = m_description->text();
	part.tags = m_tags->text();
	part.label = m_label->text().simplified();
	part.shape = PartMaker::Shape(m_shape->currentData().toInt());
	Q_FOREACH (const QString & line, m_pins->toPlainText().split('\n')) {
		if (!line.simplified().isEmpty()) part.pins << line.simplified();
	}
	part.spacing = m_spacing->value();
	part.rowSpacing = m_rowSpacing->value();
	part.leg = m_leg->value();
	part.length = m_length->value();
	part.width = m_width->value();
	return part;
}

void PartMakerDialog::updateForm()
{
	if (m_report == nullptr) return;		// still being made
	const PartMaker now = part();
	m_rowSpacing->setEnabled(now.shape == PartMaker::TwoRows);
	m_width->setEnabled(now.shape != PartMaker::Round);
	PartMaker::Field field;
	const QString problem = now.problem(field);
	m_report->setPlainText(problem.isEmpty() ? now.report() : problem);
}

void PartMakerDialog::accept()
{
	PartMaker::Field field;
	const QString problem = part().problem(field);
	if (problem.isEmpty()) {
		QDialog::accept();
		return;
	}
	QMessageBox::warning(this, windowTitle(), problem);
	QWidget * where = m_title;
	if (field == PartMaker::PinsField) where = m_pins;
	else if (field == PartMaker::SpacingField) where = m_spacing;
	else if (field == PartMaker::RowField) where = m_rowSpacing;
	else if (field == PartMaker::LegField) where = m_leg;
	where->setFocus(Qt::OtherFocusReason);
}
