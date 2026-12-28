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

#include "controlnames.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QTextEdit>

static constexpr int MaxLevels = 3;			// how far up to look for a label
static constexpr int MaxDistance = 250;		// pixels

static bool isField(QWidget * widget)
{
	return qobject_cast<QLineEdit *>(widget) || qobject_cast<QComboBox *>(widget) || qobject_cast<QAbstractSpinBox *>(widget)
		|| qobject_cast<QTextEdit *>(widget) || qobject_cast<QPlainTextEdit *>(widget) || qobject_cast<QAbstractSlider *>(widget)
		|| qobject_cast<QAbstractItemView *>(widget);
}

static bool hasWords(const QString & text)
{
	static const QRegularExpression wordCharacter("\\w", QRegularExpression::UseUnicodePropertiesOption);
	return text.contains(wordCharacter);
}

static QString plainText(QString text)
{
	static const QRegularExpression tags("<[^>]*>");
	text = text.remove(tags).simplified();
	while (text.endsWith(':')) text.chop(1);
	return text;
}

static QString labelNear(QWidget * control)
{
	QWidget * ancestor = control->parentWidget();
	for (int level = 0; ancestor != nullptr && level < MaxLevels; level++, ancestor = ancestor->parentWidget()) {
		const QRect field(control->mapTo(ancestor, QPoint(0, 0)), control->size());
		QString best;
		int bestDistance = 2 * MaxDistance;
		Q_FOREACH (QLabel * label, ancestor->findChildren<QLabel *>()) {
			if (!label->isVisible()) continue;
			const QString text = plainText(label->text());
			if (!hasWords(text)) continue;
			const QRect rect(label->mapTo(ancestor, QPoint(0, 0)), label->size());
			const bool beside = rect.right() <= field.left() + 1 && rect.top() <= field.bottom() && rect.bottom() >= field.top();
			const bool above = rect.bottom() <= field.top() + 1 && rect.left() <= field.right() && rect.right() >= field.left();
			if (!beside && !above) continue;
			int distance = beside ? field.left() - rect.right() : field.top() - rect.bottom();
			if (distance >= MaxDistance) continue;
			if (!beside) distance += MaxDistance;		// any label beside it is better
			if (distance >= bestDistance) continue;
			bestDistance = distance;
			best = text;
		}
		if (!best.isEmpty()) return best;
	}
	return QString();
}

void Accessibility::setControlName(QWidget * control, const QString & name)
{
	if (control == nullptr) return;
	QList<QWidget *> widgets = control->findChildren<QWidget *>();
	widgets.prepend(control);
	Q_FOREACH (QWidget * widget, widgets) {
		if (isField(widget)) widget->setAccessibleName(name);
	}
}

void Accessibility::ensureControlName(QWidget * control)
{
	auto * button = qobject_cast<QAbstractButton *>(control);
	if (button == nullptr && !isField(control)) return;
	if (!control->accessibleName().isEmpty() || control->property("noNameForScreenReaders").toBool()) return;

	QString name;
	if (button != nullptr) {
		if (hasWords(button->text())) return;
		name = plainText(button->toolTip());
	}
	else {
		// Leave it alone if a label is linked to it. Without one, Qt uses the title
		// of the group box, which is the same for every field in the group.
		Q_FOREACH (QLabel * label, control->window()->findChildren<QLabel *>()) {
			if (label->buddy() == control) return;
		}
		name = labelNear(control);
		if (name.isEmpty()) name = plainText(control->toolTip());
	}
	if (!name.isEmpty()) control->setAccessibleName(name);
}
