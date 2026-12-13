#include "entryeditdialog.h"

#include <QCalendarWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <QVBoxLayout>

EntryEditDialog::EntryEditDialog(const QVector<Task>& tasks, QWidget *parent)
    : QDialog(parent)
    , m_tasks(tasks)
{
    setWindowTitle("Новая запись времени");
    setMinimumWidth(450);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_taskCombo = new QComboBox(this);
    for (const Task& t : m_tasks) {
        m_taskCombo->addItem(t.title, t.id);
    }

    m_dateEdit = new QDateEdit(QDate::currentDate(), this);
    m_dateEdit->setCalendarPopup(true);
    if (QCalendarWidget *calendar = m_dateEdit->calendarWidget()) {
        calendar->setMinimumSize(300, 200);
    }

    m_startTimeEdit = new QTimeEdit(QTime::currentTime(), this);

    // Поля ввода длительности (Часы : Минуты : Секунды)
    auto *durationLayout = new QHBoxLayout();
    m_hoursSpin = new QSpinBox(this);
    m_hoursSpin->setRange(0, 23);

    m_minsSpin = new QSpinBox(this);
    m_minsSpin->setRange(0, 59);

    m_secsSpin = new QSpinBox(this);
    m_secsSpin->setRange(0, 59);

    durationLayout->addWidget(m_hoursSpin);
    durationLayout->addWidget(new QLabel("ч", this));
    durationLayout->addWidget(m_minsSpin);
    durationLayout->addWidget(new QLabel("м", this));
    durationLayout->addWidget(m_secsSpin);
    durationLayout->addWidget(new QLabel("с", this));

    m_notesEdit = new QLineEdit(this);
    m_notesEdit->setPlaceholderText("Что делали?");

    form->addRow("Задача:", m_taskCombo);
    form->addRow("Дата:", m_dateEdit);
    form->addRow("Время начала:", m_startTimeEdit);
    form->addRow("Длительность:", durationLayout);
    form->addRow("Заметки:", m_notesEdit);

    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    m_okButton = buttons->button(QDialogButtonBox::Ok);
    connect(m_hoursSpin, &QSpinBox::valueChanged, this, &EntryEditDialog::validateInput);
    connect(m_minsSpin, &QSpinBox::valueChanged, this, &EntryEditDialog::validateInput);
    connect(m_secsSpin, &QSpinBox::valueChanged, this, &EntryEditDialog::validateInput);

    validateInput();
}

void EntryEditDialog::validateInput() {
    if (!m_okButton) return;

    const bool hasTask = m_taskCombo->count() > 0;
    const int totalSec = m_hoursSpin->value() * 3600 + m_minsSpin->value() * 60 + m_secsSpin->value();
    m_okButton->setEnabled(hasTask && totalSec > 0);
}

void EntryEditDialog::setEntry(const TimeEntry& entry) {
    m_currentEntry = entry;
    setWindowTitle("Редактировать запись");

    const int idx = m_taskCombo->findData(entry.taskId);
    if (idx >= 0) {
        m_taskCombo->setCurrentIndex(idx);
    }

    m_dateEdit->setDate(entry.startTime.date());
    m_startTimeEdit->setTime(entry.startTime.time());

    const int h = entry.durationSec / 3600;
    const int m = (entry.durationSec % 3600) / 60;
    const int s = entry.durationSec % 60;
    m_hoursSpin->setValue(h);
    m_minsSpin->setValue(m);
    m_secsSpin->setValue(s);

    m_notesEdit->setText(entry.notes);
    validateInput();
}

TimeEntry EntryEditDialog::getEntry() const {
    TimeEntry entry = m_currentEntry;

    entry.taskId = m_taskCombo->currentData().toInt();
    entry.taskTitle = m_taskCombo->currentText();

    for (const Task& t : m_tasks) {
        if (t.id == entry.taskId) {
            entry.category = t.category;
            break;
        }
    }

    entry.startTime = QDateTime(m_dateEdit->date(), m_startTimeEdit->time());
    entry.durationSec = m_hoursSpin->value() * 3600 + m_minsSpin->value() * 60 + m_secsSpin->value();
    entry.endTime = entry.startTime.addSecs(entry.durationSec);
    entry.notes = m_notesEdit->text().trimmed();

    return entry;
}
