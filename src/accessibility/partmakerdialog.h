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

#ifndef PARTMAKERDIALOG_H
#define PARTMAKERDIALOG_H

#include "partmaker.h"

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;

/** A form for making a part from the measurements in its datasheet. */
class PartMakerDialog : public QDialog
{
	Q_OBJECT

public:
	explicit PartMakerDialog(QWidget * parent = nullptr);

	PartMaker part() const;

public Q_SLOTS:
	void accept() override;

protected:
	void updateForm();

	QLineEdit * m_title = nullptr;
	QLineEdit * m_description = nullptr;
	QLineEdit * m_tags = nullptr;
	QLineEdit * m_label = nullptr;
	QComboBox * m_shape = nullptr;
	QPlainTextEdit * m_pins = nullptr;
	QDoubleSpinBox * m_spacing = nullptr;
	QDoubleSpinBox * m_rowSpacing = nullptr;
	QDoubleSpinBox * m_leg = nullptr;
	QDoubleSpinBox * m_length = nullptr;
	QDoubleSpinBox * m_width = nullptr;
	QPlainTextEdit * m_report = nullptr;
};

#endif
