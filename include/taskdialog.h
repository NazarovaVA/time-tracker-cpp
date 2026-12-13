#ifndef TASKDIALOG_H
#define TASKDIALOG_H

#include <QDialog>

#include "task.h"

class QComboBox;
class QLineEdit;
class QPushButton;

/**
 * @brief Диалоговое окно создания и редактирования задачи.
 */
class TaskDialog : public QDialog {
    Q_OBJECT

public:
    explicit TaskDialog(QWidget *parent = nullptr);

    void setTask(const Task& task);
    Task getTask() const;

private slots:
    void checkInput();

private:
    int m_taskId = 0;
    QLineEdit *m_titleEdit = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_tagsEdit = nullptr;
    QPushButton *m_okButton = nullptr;
};

#endif // TASKDIALOG_H

