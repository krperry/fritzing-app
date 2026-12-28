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

#ifndef PARTCHOOSERDIALOG_H
#define PARTCHOOSERDIALOG_H

#include "insidedialog.h"

#include <QPointer>
#include <QStringList>
#include <QTimer>

class ModelPart;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class SketchWidget;

/** Finds a part by typing a few words, and picks it from a plain list. */
class PartChooserDialog : public InsideDialog
{
	Q_OBJECT

public:
	explicit PartChooserDialog(SketchWidget * sketch, QWidget * parent = nullptr);

	ModelPart * chosenPart() const;

	static QList<ModelPart *> rank(const QList<ModelPart *> & parts, const QString & text, const QStringList & commonIDs);

protected:
	bool eventFilter(QObject * object, QEvent * event) override;
	void search();
	void goToResults();
	void showDescription();

	QPointer<SketchWidget> m_sketch;
	QLineEdit * m_searchEdit = nullptr;
	QListWidget * m_results = nullptr;
	QLabel * m_count = nullptr;
	QLabel * m_description = nullptr;
	QPushButton * m_okButton = nullptr;
	QTimer m_searchTimer;
	QStringList m_commonIDs;		// the parts in the Core bin, in order
	QString m_searched;
	QList<ModelPart *> m_parts;
};

#endif
