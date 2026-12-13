#include "taskdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

TaskDialog::TaskDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Новая задача");
    setFixedSize(350, 200);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("Например, Лаба по ТИП");

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setEditable(true); // Можно выбрать из списка или ввести свою
    m_categoryCombo->addItems({"Учёба", "Работа", "Личное", "Спорт"});

    m_tagsEdit = new QLineEdit(this);
    m_tagsEdit->setPlaceholderText("через запятую: вуз, срочно");

    form->addRow("Название:", m_titleEdit);
    form->addRow("Категория:", m_categoryCombo);
    form->addRow("Теги:", m_tagsEdit);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // Блокируем кнопку ОК, пока не введено название задачи
    m_okButton = buttons->button(QDialogButtonBox::Ok);
    m_okButton->setEnabled(false);
    connect(m_titleEdit, &QLineEdit::textChanged, this, &TaskDialog::checkInput);
}

void TaskDialog::checkInput() {
    if (m_okButton) {
        m_okButton->setEnabled(!m_titleEdit->text().trimmed().isEmpty());
    }
}

void TaskDialog::setTask(const Task& task) {
    m_taskId = task.id;
    m_titleEdit->setText(task.title);

    const int idx = m_categoryCombo->findText(task.category);
    if (idx >= 0) {
        m_categoryCombo->setCurrentIndex(idx);
    } else {
        m_categoryCombo->setEditText(task.category);
    }

    m_tagsEdit->setText(task.tags.join(", "));
    setWindowTitle("Редактировать задачу");
}

Task TaskDialog::getTask() const {
    Task task;
    task.id = m_taskId;
    task.title = m_titleEdit->text().trimmed();

    const QString category = m_categoryCombo->currentText().trimmed();
    task.category = category.isEmpty() ? "Без категории" : category;

    const QString tagsStr = m_tagsEdit->text().trimmed();
    if (!tagsStr.isEmpty()) {
        const QStringList list = tagsStr.split(',', Qt::SkipEmptyParts);
        for (const QString& str : list) {
            const QString trimmedTag = str.trimmed();
            if (!trimmedTag.isEmpty()) {
                task.tags.append(trimmedTag);
            }
        }
    }
    return task;
}

