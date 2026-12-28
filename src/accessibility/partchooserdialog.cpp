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

#include "partchooserdialog.h"

#include "announce.h"
#include "quietaccessible.h"
#include "model/modelpart.h"
#include "partsbinpalette/binmanager/binmanager.h"
#include "sketch/sketchwidget.h"

#include <QDialogButtonBox>
#include <QFile>
#include <QHash>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextDocumentFragment>
#include <QVBoxLayout>
#include <QXmlStreamReader>

#include <algorithm>

static constexpr int SearchDelay = 350;			// ms after the last letter
static constexpr int MaxResults = 200;
static constexpr int MaxDescription = 300;

static QStringList coreBinIDs()
{
	QStringList result;
	QFile file(BinManager::CorePartsBinLocation);
	if (!file.open(QIODevice::ReadOnly)) return result;
	QXmlStreamReader xml(&file);
	while (!xml.atEnd()) {
		if (xml.readNext() != QXmlStreamReader::StartElement) continue;
		const QString id = xml.attributes().value("moduleIdRef").toString();
		if (!id.isEmpty()) result.append(id);
	}
	return result;
}

PartChooserDialog::PartChooserDialog(SketchWidget * sketch, QWidget * parent) : InsideDialog(tr("Choose a Part"), parent), m_sketch(sketch)
{
	Accessibility::readOnlyFocus(this);
	m_commonIDs = coreBinIDs();
	resize(520, 420);

	auto * layout = new QVBoxLayout(this);
	auto * searchLabel = new QLabel(tr("Search for a part, such as resistor:"), this);
	m_searchEdit = new QLineEdit(this);
	// no access key in the label: screen readers read it out every time
	searchLabel->setBuddy(m_searchEdit);
	layout->addWidget(searchLabel);
	layout->addWidget(m_searchEdit);

	m_count = new QLabel(this);
	layout->addWidget(m_count);

	m_results = new QListWidget(this);
	m_results->setAccessibleName(tr("Parts found"));
	QuietAccessible::makeQuiet(m_results);
	layout->addWidget(m_results, 1);

	m_description = new QLabel(this);
	m_description->setWordWrap(true);
	m_description->setTextFormat(Qt::PlainText);
	layout->addWidget(m_description);

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_okButton = buttons->button(QDialogButtonBox::Ok);
	m_okButton->setEnabled(false);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	m_searchTimer.setSingleShot(true);
	m_searchTimer.setInterval(SearchDelay);
	connect(&m_searchTimer, &QTimer::timeout, this, [this]() {
		search();
		Accessibility::announce(m_searchEdit, m_count->text());
	});
	connect(m_searchEdit, &QLineEdit::textChanged, &m_searchTimer, qOverload<>(&QTimer::start));
	connect(m_results, &QListWidget::currentRowChanged, this, &PartChooserDialog::showDescription);
	connect(m_results, &QListWidget::itemDoubleClicked, this, &QDialog::accept);
	m_searchEdit->installEventFilter(this);
	m_results->installEventFilter(this);
	m_searchEdit->setFocus();
}

ModelPart * PartChooserDialog::chosenPart() const
{
	const int row = m_results->currentRow();
	return (row < 0 || row >= m_parts.count()) ? nullptr : m_parts.at(row);
}

bool PartChooserDialog::eventFilter(QObject * object, QEvent * event)
{
	if (object == m_results && event->type() == QEvent::FocusIn && m_results->currentRow() < 0 && m_results->count() > 0) {
		// Qt would go to the first result without selecting it
		m_results->setCurrentRow(0);
	}
	if (event->type() == QEvent::KeyPress) {
		const int key = static_cast<QKeyEvent *>(event)->key();
		const bool enter = key == Qt::Key_Return || key == Qt::Key_Enter;
		if (object == m_searchEdit && (enter || key == Qt::Key_Down)) {
			goToResults();
			return true;
		}
		if (object == m_results) {
			if (enter && chosenPart() != nullptr) {
				accept();
				return true;
			}
			if (key == Qt::Key_Up && m_results->currentRow() == 0) {
				m_searchEdit->setFocus(Qt::OtherFocusReason);
				return true;
			}
		}
	}
	return InsideDialog::eventFilter(object, event);
}

QList<ModelPart *> PartChooserDialog::rank(const QList<ModelPart *> & parts, const QString & text, const QStringList & commonIDs)
{
	// Common parts that are named after the search come first, in the order of
	// the Core bin. Then other parts named after it, before those that only
	// mention it somewhere, and surface mount parts last in each group, as
	// they do not fit a breadboard.
	const QString wanted = text.simplified();
	const QRegularExpression word("\\b" + QRegularExpression::escape(wanted) + "\\b", QRegularExpression::CaseInsensitiveOption);
	auto score = [&](ModelPart * part) {
		const QString title = part->title();
		if (title.compare(wanted, Qt::CaseInsensitive) == 0) return 0;
		int result = 4;
		if (title.contains(word)) result = 1;
		else if (title.startsWith(wanted, Qt::CaseInsensitive)) result = 2;
		else if (title.contains(wanted, Qt::CaseInsensitive)) result = 3;
		return result;
	};
	auto isSurfaceMount = [](ModelPart * part) {
		return part->properties().value("package").contains("SMD", Qt::CaseInsensitive);
	};
	QList<QPair<int, ModelPart *>> scored;
	Q_FOREACH (ModelPart * part, parts) {
		const int match = score(part);
		const int common = (match < 4) ? commonIDs.indexOf(part->moduleID()) : -1;
		if (common >= 0) scored.append({common - commonIDs.count(), part});
		else scored.append({match * 2 + (isSurfaceMount(part) ? 1 : 0), part});
	}
	std::stable_sort(scored.begin(), scored.end(), [](const auto & a, const auto & b) {
		if (a.first != b.first) return a.first < b.first;
		if (a.first >= 8) return false;		// only mentioned somewhere
		return a.second->title().length() < b.second->title().length();
	});
	QList<ModelPart *> result;
	for (const auto & pair : scored) result.append(pair.second);
	return result;
}

void PartChooserDialog::search()
{
	m_searchTimer.stop();
	m_searched = m_searchEdit->text().simplified();
	m_results->clear();
	m_parts.clear();
	m_okButton->setEnabled(false);
	if (m_searched.isEmpty() || m_sketch == nullptr) {
		m_count->clear();
		return;
	}

	const QList<ModelPart *> found = rank(m_sketch->findPlaceableParts(m_searched), m_searched, m_commonIDs);
	m_parts = found.mid(0, MaxResults);

	QHash<QString, int> titles;
	Q_FOREACH (ModelPart * part, m_parts) titles[part->title()]++;
	Q_FOREACH (ModelPart * part, m_parts) {
		QStringList text { part->title() };
		if (titles.value(part->title()) > 1) {
			// tell parts with the same name apart
			const QHash<QString, QString> properties = part->properties();
			Q_FOREACH (const QString & name, QStringList({"variant", "package", "pins", "pin spacing"})) {
				const QString value = properties.value(name);
				if (!value.isEmpty()) text << QString("%1 %2").arg(name, value);
			}
		}
		m_results->addItem(text.join(", "));
	}

	if (found.isEmpty()) m_count->setText(tr("No parts found"));
	else if (found.count() > MaxResults) m_count->setText(tr("%1 parts found, showing the first %2").arg(found.count()).arg(MaxResults));
	else if (found.count() == 1) m_count->setText(tr("1 part found"));
	else m_count->setText(tr("%1 parts found").arg(found.count()));
}

void PartChooserDialog::goToResults()
{
	if (m_searchEdit->text().simplified() != m_searched) search();
	if (m_results->count() == 0) {
		Accessibility::announce(m_searchEdit, m_searched.isEmpty() ? tr("Type the name of a part first") : m_count->text());
		return;
	}
	if (m_results->currentRow() < 0) m_results->setCurrentRow(0);
	m_results->setFocus(Qt::OtherFocusReason);
}

void PartChooserDialog::showDescription()
{
	ModelPart * part = chosenPart();
	m_okButton->setEnabled(part != nullptr);
	if (part == nullptr) {
		m_description->clear();
		return;
	}
	QString text = QTextDocumentFragment::fromHtml(part->description()).toPlainText().simplified();
	if (text.length() > MaxDescription) text = text.left(MaxDescription) + "...";
	m_description->setText(text);
	if (QListWidgetItem * item = m_results->currentItem()) item->setData(Qt::AccessibleDescriptionRole, text);
}
