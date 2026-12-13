#ifndef ENTRYEDITDIALOG_H
#define ENTRYEDITDIALOG_H

#include <QDialog>
#include <QVector>

#include "task.h"
#include "timeentry.h"

class QComboBox;
class QDateEdit;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTimeEdit;

/**
 * @brief Диалоговое окно ручного добавления и редактирования записи о затраченном времени.
 */
class EntryEditDialog : public QDialog {
    Q_OBJECT

public:
    explicit EntryEditDialog(const QVector<Task>& tasks, QWidget *parent = nullptr);

    void setEntry(const TimeEntry& entry);
    TimeEntry getEntry() const;

private slots:
    void validateInput();

private:
    QVector<Task> m_tasks;
    TimeEntry m_currentEntry;

    QComboBox *m_taskCombo = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QTimeEdit *m_startTimeEdit = nullptr;
    QSpinBox *m_hoursSpin = nullptr;
    QSpinBox *m_minsSpin = nullptr;
    QSpinBox *m_secsSpin = nullptr;
    QLineEdit *m_notesEdit = nullptr;
    QPushButton *m_okButton = nullptr;
};

#endif // ENTRYEDITDIALOG_H
