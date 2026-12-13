#ifndef DASHBOARDPAGE_H
#define DASHBOARDPAGE_H

#include <QUndoStack>
#include <QVector>
#include <QWidget>

#include "entryeditdialog.h"
#include "storage.h"
#include "task.h"
#include "timeentry.h"
#include "timer.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QTableWidget;

/**
 * @brief Главная рабочая страница приложения (Дашборд).
 *
 * Объединяет управление задачами, таймер отслеживания времени,
 * таблицу истории записей с фильтрацией, поддержкой Undo/Redo и импортом/экспортом CSV.
 */
class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(QWidget *parent = nullptr);

    void removeEntry(int entryId);
    void insertEntry(const TimeEntry &entry);
    void setTimeFormat(bool showSeconds);
    const QVector<TimeEntry>& getEntries() const { return m_entries; }

    void stopAndSave();
    void saveTimerState();

    void triggerStartPause();
    void triggerStop();
    bool isTimerRunning() const { return m_timer->isRunning(); }
    bool startTaskById(int taskId);

    void importCSV();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

signals:
    void timerTicked(const QString &taskTitle, const QString &timeStr);
    void timerStopped();

private slots:
    void updateClock(int seconds);
    void updateButtons();
    void onEditTaskClicked();
    void onDeleteTaskClicked();

private:
    Storage m_storage;
    Timer *m_timer = nullptr;
    QUndoStack *m_undoStack = nullptr;

    QVector<Task> m_tasks;
    int m_nextTaskId = 1;

    QVector<TimeEntry> m_entries;
    int m_nextEntryId = 1;
    bool m_showSeconds = true;

    // Элементы блока таймера
    QComboBox *m_taskCombo = nullptr;
    QPushButton *m_btnAddTask = nullptr;
    QPushButton *m_btnEditTask = nullptr;
    QPushButton *m_btnDeleteTask = nullptr;
    QLabel *m_clockLabel = nullptr;
    QPushButton *m_btnStart = nullptr;
    QPushButton *m_btnPause = nullptr;
    QPushButton *m_btnStop = nullptr;

    // Элементы блока таблицы и фильтров
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_periodCombo = nullptr;
    QComboBox *m_tagFilterCombo = nullptr;
    QTableWidget *m_table = nullptr;

    void refreshTable();
    void refreshCombo();
    void updateTagFilter();
    void showContextMenu(const QPoint &pos);
    void editEntry(int entryId);
    void applyFilters();
    void exportToCSV();
    void restoreTimerState();
    void addEntryWithMidnightSplit(TimeEntry entry);
    int parseDuration(const QString &timeStr) const;
    bool canDeleteTask(int taskId) const;
    void copySelectedEntries();
};

#endif // DASHBOARDPAGE_H
