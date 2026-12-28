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

#include "timedreadingsdialog.h"

#include "announce.h"
#include "tone.h"
#include "utils/folderutils.h"

#include <QAbstractTableModel>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

#include <algorithm>

namespace {

/** One row for each step, and one column for each signal. */
class ReadingsModel : public QAbstractTableModel
{
public:
	ReadingsModel(const TimedReadings & readings, QObject * parent) : QAbstractTableModel(parent), m_readings(readings) {}

	void setSteps(const QList<int> & steps, bool all)
	{
		beginResetModel();
		m_steps = steps;
		m_all = all;
		endResetModel();
	}
	int stepAt(int row) const { return m_all ? row : m_steps.value(row); }
	int rowOf(int step) const
	{
		if (m_all) return step;
		return std::max(0, int(std::upper_bound(m_steps.begin(), m_steps.end(), step) - m_steps.begin()) - 1);
	}

	int rowCount(const QModelIndex & parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : m_all ? m_readings.count() : int(m_steps.count());
	}
	int columnCount(const QModelIndex & parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : int(m_readings.signalList().count()) + 1;
	}
	QString heading(int column) const
	{
		return column == 0 ? TimedReadings::tr("Time") : m_readings.signalList().at(column - 1).name;
	}
	QVariant headerData(int section, Qt::Orientation orientation, int role) const override
	{
		if (role != Qt::DisplayRole || orientation != Qt::Horizontal || section >= columnCount()) return QVariant();
		return heading(section);
	}
	QVariant data(const QModelIndex & index, int role) const override
	{
		if (!index.isValid()) return QVariant();
		const int step = stepAt(index.row());
		if (role == Qt::AccessibleTextRole && index.column() > 0) {
			// screen readers do not all say the headers of a table
			return QString("%1, %2, %3").arg(data(index, Qt::DisplayRole).toString(), heading(index.column()), TimedReadings::seconds(m_readings.timeAt(step)));
		}
		if (role != Qt::DisplayRole) return QVariant();
		return index.column() == 0 ? TimedReadings::seconds(m_readings.timeAt(step))
								   : m_readings.value(m_readings.signalList().at(index.column() - 1), step);
	}

private:
	const TimedReadings & m_readings;
	QList<int> m_steps;
	bool m_all = true;
};

}

TimedReadingsDialog::TimedReadingsDialog(const TimedReadings & readings, int step, const QString & fileName, QWidget * parent)
	: QDialog(parent), m_readings(readings), m_fileName(fileName)
{
	setWindowTitle(tr("Readings Over Time"));
	Accessibility::readOnlyFocus(this);
	resize(680, 560);
	auto * layout = new QVBoxLayout(this);

	auto * summary = new QPlainTextEdit(m_readings.describeAll().join(".\n") + ".", this);
	summary->setAccessibleName(tr("Summary"));
	summary->setReadOnly(true);
	summary->setTabChangesFocus(true);
	summary->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
	layout->addWidget(summary, 1);

	auto * model = new ReadingsModel(m_readings, this);
	m_table = new QTableView(this);
	m_table->setAccessibleName(tr("Readings"));
	m_table->setModel(model);
	m_table->setTabKeyNavigation(false);
	m_table->setSelectionMode(QAbstractItemView::SingleSelection);
	m_table->verticalHeader()->hide();
	m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	layout->addWidget(m_table, 3);

	const QList<int> steps = m_readings.switchSteps();
	m_onlySwitches = new QCheckBox(tr("&Only show when something goes high or low, or on or off"), this);
	m_onlySwitches->setEnabled(!steps.isEmpty());
	layout->addWidget(m_onlySwitches);
	connect(m_onlySwitches, &QCheckBox::toggled, this, [this, model, steps](bool only) {
		const int step = model->stepAt(std::max(0, m_table->currentIndex().row()));
		model->setSteps(steps, !only);
		goToRow(model->rowOf(step));
		Accessibility::announce(m_onlySwitches, tr("%1 rows").arg(model->rowCount()));
	});

	auto * sound = new QHBoxLayout;
	layout->addLayout(sound);
	auto * signalLabel = new QLabel(tr("Soun&d of:"), this);
	m_signal = new QComboBox(this);
	for (const TimedReadings::Signal & signal : m_readings.signalList()) m_signal->addItem(signal.name);
	signalLabel->setBuddy(m_signal);
	auto * speedLabel = new QLabel(tr("S&peed:"), this);
	m_speed = new QComboBox(this);
	m_speed->addItem(tr("Normal, 3 seconds"), 3);
	m_speed->addItem(tr("Slow, 8 seconds"), 8);
	m_speed->addItem(tr("Very slow, 20 seconds"), 20);
	speedLabel->setBuddy(m_speed);
	auto * play = new QPushButton(tr("Pla&y"), this);
	play->setAccessibleDescription(tr("A higher pitch is a higher value"));
	auto * stop = new QPushButton(tr("S&top"), this);
	sound->addWidget(signalLabel);
	sound->addWidget(m_signal, 1);
	sound->addWidget(speedLabel);
	sound->addWidget(m_speed);
	sound->addWidget(play);
	sound->addWidget(stop);
	connect(play, &QPushButton::clicked, this, &TimedReadingsDialog::playChosen);
	connect(stop, &QPushButton::clicked, this, []() { Accessibility::stopSound(); });

	auto * buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, this);
	Q_FOREACH (QAbstractButton * button, buttons->buttons()) {
		if (auto * push = qobject_cast<QPushButton *>(button)) push->setAutoDefault(false);
	}
	play->setAutoDefault(false);
	stop->setAutoDefault(false);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &TimedReadingsDialog::save);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	goToRow(step);
	summary->setFocus();
}

TimedReadingsDialog::~TimedReadingsDialog()
{
	Accessibility::stopSound();
}

void TimedReadingsDialog::goToRow(int row)
{
	const QModelIndex index = m_table->model()->index(std::clamp(row, 0, std::max(0, m_table->model()->rowCount() - 1)), 0);
	m_table->setCurrentIndex(index);
	m_table->scrollTo(index);
}

void TimedReadingsDialog::play(const TimedReadings::Signal & signal, double seconds)
{
	Accessibility::playLevels(TimedReadings::levels(signal), seconds);
}

void TimedReadingsDialog::playChosen()
{
	const auto & all = m_readings.signalList();
	if (m_signal->currentIndex() < 0 || m_signal->currentIndex() >= all.count()) return;
	play(all.at(m_signal->currentIndex()), m_speed->currentData().toDouble());
}

void TimedReadingsDialog::save()
{
	const QString path = FolderUtils::getSaveFileName(this, windowTitle(), FolderUtils::openSaveFolder() + "/" + m_fileName, tr("Spreadsheet text (*.csv)"));
	if (path.isEmpty()) return;
	QFile file(path);
	// Excel needs the mark at the start to read the letters correctly
	const QByteArray text = QByteArray("\xEF\xBB\xBF") + m_readings.toCsv().toUtf8();
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(text) != text.size() || !file.flush()) {
		QMessageBox::warning(this, windowTitle(), tr("The file could not be saved: %1").arg(file.errorString()));
		return;
	}
	m_savedFile = path;
	accept();
}
