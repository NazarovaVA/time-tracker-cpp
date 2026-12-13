#include "dashboardpage.h"

#include <algorithm>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QShortcut>
#include <QTableWidget>
#include <QTextStream>
#include <QUndoCommand>
#include <QVBoxLayout>

#include "taskdialog.h"

class DeleteEntryCommand : public QUndoCommand {
public:
    DeleteEntryCommand(DashboardPage *page, const TimeEntry &entry)
        : m_page(page), m_entry(entry) {
        setText("Удаление записи");
    }
    void undo() override { m_page->insertEntry(m_entry); }
    void redo() override { m_page->removeEntry(m_entry.id); }

private:
    DashboardPage *m_page;
    TimeEntry m_entry;
};

class DeleteMultipleEntriesCommand : public QUndoCommand {
public:
    DeleteMultipleEntriesCommand(DashboardPage *page, const QVector<TimeEntry> &entries)
        : m_page(page), m_entries(entries) {
        setText("Удаление нескольких записей");
    }
    void undo() override {
        for (const TimeEntry &e : m_entries) m_page->insertEntry(e);
    }
    void redo() override {
        for (const TimeEntry &e : m_entries) m_page->removeEntry(e.id);
    }

private:
    DashboardPage *m_page;
    QVector<TimeEntry> m_entries;
};

DashboardPage::DashboardPage(QWidget *parent) : QWidget(parent) {
    m_storage.load(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
    m_timer = new Timer(this);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 30, 40, 30);
    mainLayout->setSpacing(20);

    // ==========================================
    // КАРТОЧКА 1: ТАЙМЕР И УПРАВЛЕНИЕ ЗАДАЧАМИ
    // ==========================================
    auto *timerCard = new QFrame(this);
    timerCard->setObjectName("timerCard");
    timerCard->installEventFilter(this);
    timerCard->setAttribute(Qt::WA_StyledBackground, true);

    auto *timerCardLayout = new QVBoxLayout(timerCard);
    timerCardLayout->setContentsMargins(30, 30, 30, 30);
    timerCardLayout->setSpacing(15);

    auto *taskRow = new QHBoxLayout();
    auto *taskLabel = new QLabel("Текущая задача:", timerCard);
    taskLabel->setObjectName("taskLabel");

    m_taskCombo = new QComboBox(timerCard);
    m_taskCombo->setObjectName("taskCombo");
    m_taskCombo->setMinimumWidth(300);
    for (const Task& t : m_tasks) {
        m_taskCombo->addItem(t.title, t.id);
    }

    m_btnAddTask = new QPushButton("+", timerCard);
    m_btnAddTask->setObjectName("btnAddTask");
    m_btnAddTask->setFixedSize(40, 40);
    m_btnAddTask->setCursor(Qt::PointingHandCursor);
    m_btnAddTask->setToolTip("Создать новую задачу");

    m_btnEditTask = new QPushButton("✏️", timerCard);
    m_btnEditTask->setObjectName("btnAddTask");
    m_btnEditTask->setFixedSize(40, 40);
    m_btnEditTask->setCursor(Qt::PointingHandCursor);
    m_btnEditTask->setToolTip("Редактировать выбранную задачу");

    m_btnDeleteTask = new QPushButton("🗑", timerCard);
    m_btnDeleteTask->setObjectName("btnAddTask");
    m_btnDeleteTask->setFixedSize(40, 40);
    m_btnDeleteTask->setCursor(Qt::PointingHandCursor);
    m_btnDeleteTask->setToolTip("Удалить выбранную задачу");

    auto *btnManualAdd = new QPushButton("✍️ Вручную", timerCard);
    btnManualAdd->setObjectName("btnExport");
    btnManualAdd->setCursor(Qt::PointingHandCursor);

    taskRow->addWidget(taskLabel);
    taskRow->addWidget(m_taskCombo);
    taskRow->addWidget(m_btnAddTask);
    taskRow->addWidget(m_btnEditTask);
    taskRow->addWidget(m_btnDeleteTask);
    taskRow->addStretch();
    taskRow->addWidget(btnManualAdd);
    timerCardLayout->addLayout(taskRow);

    m_clockLabel = new QLabel("00:00:00", timerCard);
    m_clockLabel->setAlignment(Qt::AlignCenter);
    m_clockLabel->setObjectName("clockLabel");

    QFont clockFont("Shantell Sans");
    clockFont.setPointSize(72);
    clockFont.setBold(true);
    m_clockLabel->setFont(clockFont);
    timerCardLayout->addWidget(m_clockLabel);

    auto *btnRow = new QHBoxLayout();
    m_btnStart = new QPushButton("▶ Старт", timerCard);
    m_btnPause = new QPushButton("⏸ Пауза", timerCard);
    m_btnStop = new QPushButton("⏹ Стоп", timerCard);

    m_btnStart->setObjectName("btnStart");
    m_btnPause->setObjectName("btnPause");
    m_btnStop->setObjectName("btnStop");

    m_btnStart->setFixedHeight(50);
    m_btnPause->setFixedHeight(50);
    m_btnStop->setFixedHeight(50);

    btnRow->addStretch();
    btnRow->addWidget(m_btnStart);
    btnRow->addWidget(m_btnPause);
    btnRow->addWidget(m_btnStop);
    btnRow->addStretch();
    timerCardLayout->addLayout(btnRow);

    mainLayout->addWidget(timerCard);

    // ==========================================
    // КАРТОЧКА 2: ФИЛЬТРЫ И ТАБЛИЦА ЗАПИСЕЙ
    // ==========================================
    auto *tableCard = new QFrame(this);
    tableCard->setObjectName("tableCard");
    tableCard->installEventFilter(this);
    tableCard->setAttribute(Qt::WA_StyledBackground, true);

    auto *tableCardLayout = new QVBoxLayout(tableCard);
    tableCardLayout->setContentsMargins(20, 20, 20, 20);
    tableCardLayout->setSpacing(15);

    auto *filterRow = new QHBoxLayout();
    m_searchEdit = new QLineEdit(tableCard);
    m_searchEdit->setPlaceholderText("🔍 Поиск...");
    m_searchEdit->setObjectName("searchEdit");
    m_searchEdit->setFixedWidth(250);

    m_periodCombo = new QComboBox(tableCard);
    m_periodCombo->addItems({"Всё время", "Сегодня", "Неделя", "Месяц"});
    m_periodCombo->setObjectName("filterCombo");

    m_tagFilterCombo = new QComboBox(tableCard);
    m_tagFilterCombo->setObjectName("filterCombo");
    m_tagFilterCombo->addItem("Все теги");

    auto *btnExport = new QPushButton("📥 Экспорт CSV", tableCard);
    btnExport->setObjectName("btnExport");
    btnExport->setCursor(Qt::PointingHandCursor);

    filterRow->addWidget(m_searchEdit);
    filterRow->addWidget(m_periodCombo);
    filterRow->addWidget(m_tagFilterCombo);
    filterRow->addStretch();
    filterRow->addWidget(btnExport);
    tableCardLayout->addLayout(filterRow);

    // Настройка таблицы истории записей
    m_table = new QTableWidget(0, 5, tableCard);
    m_table->setObjectName("mainTable");
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setHorizontalHeaderLabels({"Дата", "Задача", "Категория", "Время", "Заметки"});
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_table->verticalHeader()->setVisible(false);
    m_table->setShowGrid(false);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);

    QHeaderView *header = m_table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignCenter);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(40);
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::Stretch);

    m_table->setColumnWidth(0, 120);
    m_table->setColumnWidth(2, 140);
    m_table->setColumnWidth(3, 120);

    tableCardLayout->addWidget(m_table);
    mainLayout->addWidget(tableCard, 1);

    // Стек отмены и горячие клавиши
    m_undoStack = new QUndoStack(this);

    auto *undoShortcut = new QShortcut(QKeySequence::Undo, this);
    connect(undoShortcut, &QShortcut::activated, m_undoStack, &QUndoStack::undo);

    auto *copyShortcut = new QShortcut(QKeySequence::Copy, this);
    copyShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(copyShortcut, &QShortcut::activated, this, &DashboardPage::copySelectedEntries);

    // Подключение сигналов и слотов
    connect(m_btnAddTask, &QPushButton::clicked, this, [this]() {
        TaskDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            Task newTask = dlg.getTask();
            newTask.id = m_nextTaskId++;
            m_tasks.append(newTask);

            m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
            m_taskCombo->addItem(newTask.title, newTask.id);
            m_taskCombo->setCurrentIndex(m_taskCombo->count() - 1);
            updateTagFilter();
        }
    });

    connect(m_btnEditTask, &QPushButton::clicked, this, &DashboardPage::onEditTaskClicked);
    connect(m_btnDeleteTask, &QPushButton::clicked, this, &DashboardPage::onDeleteTaskClicked);

    connect(btnManualAdd, &QPushButton::clicked, this, [this]() {
        if (m_tasks.isEmpty()) {
            QMessageBox::information(this, "Нет задач", "Сначала создайте хотя бы одну задачу.");
            return;
        }
        EntryEditDialog dlg(m_tasks, this);
        if (dlg.exec() == QDialog::Accepted) {
            addEntryWithMidnightSplit(dlg.getEntry());
        }
    });

    connect(m_searchEdit, &QLineEdit::textChanged, this, &DashboardPage::applyFilters);
    connect(m_periodCombo, &QComboBox::currentIndexChanged, this, &DashboardPage::applyFilters);
    connect(m_tagFilterCombo, &QComboBox::currentIndexChanged, this, &DashboardPage::applyFilters);
    connect(btnExport, &QPushButton::clicked, this, &DashboardPage::exportToCSV);
    connect(m_table, &QTableWidget::customContextMenuRequested, this, &DashboardPage::showContextMenu);

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int column) {
        Q_UNUSED(column);
        const int entryId = m_table->item(row, 0)->data(Qt::UserRole).toInt();
        for (const TimeEntry& e : m_entries) {
            if (e.id == entryId) {
                startTaskById(e.taskId);
                break;
            }
        }
    });

    connect(m_btnStart, &QPushButton::clicked, this, [this]() {
        if (m_taskCombo->count() == 0) {
            QMessageBox::information(this, "Нет задач", "Сначала создайте задачу для запуска таймера.");
            return;
        }
        m_timer->start();
        saveTimerState();
    });

    connect(m_btnPause, &QPushButton::clicked, this, [this]() {
        if (m_timer->isPaused()) {
            m_timer->resume();
        } else {
            m_timer->pause();
        }
        saveTimerState();
    });

    connect(m_btnStop, &QPushButton::clicked, this, &DashboardPage::stopAndSave);
    connect(m_timer, &Timer::tick, this, &DashboardPage::updateClock);
    connect(m_timer, &Timer::stateChanged, this, &DashboardPage::updateButtons);

    updateTagFilter();
    updateButtons();
    refreshTable();
    restoreTimerState();
}

void DashboardPage::updateClock(int seconds) {
    Q_UNUSED(seconds);
    const QString timeStr = m_timer->formatTime(m_showSeconds);

    if (m_clockLabel->text() != timeStr) {
        m_clockLabel->setText(timeStr);
        if (m_timer->isRunning()) {
            emit timerTicked(m_taskCombo->currentText(), timeStr);
        }
    }
}

void DashboardPage::updateButtons() {
    const bool running = m_timer->isRunning();
    const bool paused = m_timer->isPaused();

    m_btnStart->setEnabled(!running);
    m_btnPause->setEnabled(running);
    m_btnStop->setEnabled(running);

    m_btnPause->setText(paused ? "⏸ Продолжить" : "⏸ Пауза");

    m_taskCombo->setEnabled(!running);
    m_btnAddTask->setEnabled(!running);
    m_btnEditTask->setEnabled(!running);
    m_btnDeleteTask->setEnabled(!running);
}

void DashboardPage::refreshTable() {
    m_table->setRowCount(0);

    for (const TimeEntry& entry : m_entries) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *itemDate = new QTableWidgetItem(entry.startTime.toString("dd.MM.yyyy"));
        itemDate->setTextAlignment(Qt::AlignCenter);
        itemDate->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        itemDate->setData(Qt::UserRole, entry.id);
        m_table->setItem(row, 0, itemDate);

        auto *itemTask = new QTableWidgetItem(entry.taskTitle);
        itemTask->setTextAlignment(Qt::AlignCenter);
        itemTask->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_table->setItem(row, 1, itemTask);

        auto *itemCat = new QTableWidgetItem(entry.category);
        itemCat->setTextAlignment(Qt::AlignCenter);
        itemCat->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_table->setItem(row, 2, itemCat);

        const int h = entry.durationSec / 3600;
        const int m = (entry.durationSec % 3600) / 60;
        const int s = entry.durationSec % 60;

        const QString timeStr = m_showSeconds
                                    ? QString("%1:%2:%3").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'))
                                    : QString("%1:%2").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0'));

        auto *itemTime = new QTableWidgetItem(timeStr);
        itemTime->setTextAlignment(Qt::AlignCenter);
        itemTime->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_table->setItem(row, 3, itemTime);

        auto *itemNotes = new QTableWidgetItem(entry.notes);
        itemNotes->setTextAlignment(Qt::AlignCenter);
        itemNotes->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_table->setItem(row, 4, itemNotes);
    }

    applyFilters();
}

void DashboardPage::showContextMenu(const QPoint &pos) {
    QTableWidgetItem *item = m_table->itemAt(pos);
    if (!item) return;

    QModelIndexList selectedRows = m_table->selectionModel()->selectedRows();
    if (!m_table->selectionModel()->isRowSelected(item->row(), QModelIndex())) {
        m_table->selectRow(item->row());
        selectedRows = m_table->selectionModel()->selectedRows();
    }

    QMenu menu(this);
    QAction *editAction = menu.addAction("✏️ Редактировать");
    QAction *duplicateAction = menu.addAction("📋 Дублировать");
    QAction *copyAction = menu.addAction("📄 Копировать");

    const QString deleteText = selectedRows.size() > 1
                                   ? QString("❌ Удалить %1 записей").arg(selectedRows.size())
                                   : "❌ Удалить";
    QAction *deleteAction = menu.addAction(deleteText);

    if (selectedRows.size() > 1) {
        editAction->setEnabled(false);
        duplicateAction->setEnabled(false);
    }

    QAction *selectedAction = menu.exec(m_table->viewport()->mapToGlobal(pos));

    if (selectedAction == deleteAction) {
        if (QMessageBox::question(this, "Удаление", QString("Удалить %1 записей?").arg(selectedRows.size())) != QMessageBox::Yes) {
            return;
        }

        QVector<TimeEntry> toDelete;
        for (const QModelIndex &index : selectedRows) {
            const int entryId = m_table->item(index.row(), 0)->data(Qt::UserRole).toInt();
            for (const TimeEntry &e : m_entries) {
                if (e.id == entryId) {
                    toDelete.append(e);
                    break;
                }
            }
        }

        if (toDelete.size() == 1) {
            m_undoStack->push(new DeleteEntryCommand(this, toDelete.first()));
        } else if (!toDelete.isEmpty()) {
            m_undoStack->push(new DeleteMultipleEntriesCommand(this, toDelete));
        }
    } else if (selectedAction == editAction) {
        const int entryId = m_table->item(item->row(), 0)->data(Qt::UserRole).toInt();
        editEntry(entryId);
    } else if (selectedAction == duplicateAction) {
        const int entryId = m_table->item(item->row(), 0)->data(Qt::UserRole).toInt();
        for (const TimeEntry& e : m_entries) {
            if (e.id == entryId) {
                TimeEntry newEntry = e;
                newEntry.id = m_nextEntryId++;
                newEntry.startTime.setDate(QDate::currentDate());
                newEntry.endTime = newEntry.startTime.addSecs(newEntry.durationSec);
                newEntry.notes = "Копия: " + newEntry.notes;

                m_entries.append(newEntry);
                m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
                refreshTable();
                break;
            }
        }
    } else if (selectedAction == copyAction) {
        copySelectedEntries();
    }
}

void DashboardPage::removeEntry(int entryId) {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].id == entryId) {
            m_entries.removeAt(i);
            break;
        }
    }
    m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
    refreshTable();
}

void DashboardPage::insertEntry(const TimeEntry &entry) {
    m_entries.append(entry);
    m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
    refreshTable();
}

void DashboardPage::editEntry(int entryId) {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].id == entryId) {
            EntryEditDialog dlg(m_tasks, this);
            dlg.setEntry(m_entries[i]);

            if (dlg.exec() == QDialog::Accepted) {
                TimeEntry updated = dlg.getEntry();
                if (updated.startTime.date() != updated.endTime.date()) {
                    m_entries.removeAt(i);
                    addEntryWithMidnightSplit(updated);
                } else {
                    m_entries[i] = updated;
                    m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
                    refreshTable();
                }
            }
            break;
        }
    }
}

void DashboardPage::applyFilters() {
    const QString searchText = m_searchEdit->text().toLower().trimmed();
    const int periodIndex = m_periodCombo->currentIndex();
    const QString selectedTag = m_tagFilterCombo->currentText();
    const QDate today = QDate::currentDate();

    for (int row = 0; row < m_table->rowCount(); ++row) {
        const int entryId = m_table->item(row, 0)->data(Qt::UserRole).toInt();

        TimeEntry entry;
        bool found = false;
        for (const TimeEntry& e : m_entries) {
            if (e.id == entryId) {
                entry = e;
                found = true;
                break;
            }
        }
        if (!found) continue;

        bool matchesSearch = true;
        if (!searchText.isEmpty()) {
            matchesSearch = entry.taskTitle.toLower().contains(searchText) ||
                            entry.notes.toLower().contains(searchText);
        }

        bool matchesPeriod = true;
        const QDate entryDate = entry.startTime.date();

        if (periodIndex == 1) {
            matchesPeriod = (entryDate == today);
        } else if (periodIndex == 2) {
            const int firstDaySetting = QSettings().value("settings/firstDay", 0).toInt();
            const int dayOfWeek = today.dayOfWeek();
            const QDate startOfWeek = (firstDaySetting == 0)
                                          ? today.addDays(-(dayOfWeek - 1))
                                          : today.addDays(-(dayOfWeek % 7));
            matchesPeriod = (entryDate >= startOfWeek && entryDate <= today);
        } else if (periodIndex == 3) {
            matchesPeriod = (entryDate >= today.addMonths(-1));
        }

        bool matchesTag = true;
        if (selectedTag != "Все теги") {
            matchesTag = false;
            for (const Task &t : m_tasks) {
                if (t.id == entry.taskId) {
                    matchesTag = t.tags.contains(selectedTag);
                    break;
                }
            }
        }

        m_table->setRowHidden(row, !(matchesSearch && matchesPeriod && matchesTag));
    }
}

void DashboardPage::exportToCSV() {
    const QString fileName = QFileDialog::getSaveFileName(this, "Сохранить как CSV",
                                                          "Отчет_TimeTracker.csv",
                                                          "CSV файлы (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "\xEF\xBB\xBF";
    out << "Дата;Задача;Категория;Длительность;Заметки\n";

    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (m_table->isRowHidden(row)) continue;

        const QString date = m_table->item(row, 0)->text();
        const QString task = m_table->item(row, 1)->text();
        const QString cat = m_table->item(row, 2)->text();
        const QString time = m_table->item(row, 3)->text();

        const int entryId = m_table->item(row, 0)->data(Qt::UserRole).toInt();
        QString notes;
        for (const TimeEntry& e : m_entries) {
            if (e.id == entryId) {
                notes = e.notes;
                break;
            }
        }

        out << "\"" << date << "\";\"" << task << "\";\"" << cat << "\";\"" << time << "\";\"" << notes << "\"\n";
    }

    file.close();
    QMessageBox::information(this, "Успех", "Данные успешно экспортированы в CSV!");
}

void DashboardPage::setTimeFormat(bool showSeconds) {
    m_showSeconds = showSeconds;
    updateClock(0);
    refreshTable();
    updateTagFilter();
}

void DashboardPage::saveTimerState() {
    QSettings settings;
    settings.setValue("timer/isRunning", m_timer->isRunning());
    settings.setValue("timer/elapsed", m_timer->elapsedSeconds());
    settings.setValue("timer/taskId", m_taskCombo->currentData().toInt());
}

void DashboardPage::restoreTimerState() {
    QSettings settings;
    const bool restoreEnabled = settings.value("settings/restoreTimer", true).toBool();
    const bool wasRunning = settings.value("timer/isRunning", false).toBool();

    if (restoreEnabled && wasRunning) {
        const int taskId = settings.value("timer/taskId", -1).toInt();
        const int elapsed = settings.value("timer/elapsed", 0).toInt();

        const int index = m_taskCombo->findData(taskId);
        if (index >= 0) {
            m_taskCombo->setCurrentIndex(index);
            m_timer->setElapsedSeconds(elapsed);
            m_timer->start();
            updateButtons();
        }
    }
}

void DashboardPage::stopAndSave() {
    m_timer->pause();

    const int duration = m_timer->elapsedSeconds();
    if (duration > 0) {
        TimeEntry entry;
        entry.id = m_nextEntryId;
        entry.taskId = m_taskCombo->currentData().toInt();
        entry.taskTitle = m_taskCombo->currentText();

        for (const Task& t : m_tasks) {
            if (t.id == entry.taskId) {
                entry.category = t.category;
                break;
            }
        }

        entry.endTime = QDateTime::currentDateTime();
        entry.startTime = entry.endTime.addSecs(-duration);
        entry.durationSec = duration;

        EntryEditDialog dlg(m_tasks, this);
        dlg.setEntry(entry);

        if (dlg.exec() == QDialog::Accepted) {
            addEntryWithMidnightSplit(dlg.getEntry());
        } else {
            addEntryWithMidnightSplit(entry);
        }
    }

    m_timer->stop();
    emit timerStopped();

    QSettings settings;
    settings.setValue("timer/isRunning", false);
}

void DashboardPage::triggerStartPause() {
    if (m_timer->isRunning()) {
        if (m_timer->isPaused()) {
            m_timer->resume();
        } else {
            m_timer->pause();
        }
        saveTimerState();
    } else {
        if (m_taskCombo->count() == 0) return;
        m_timer->start();
        saveTimerState();
    }
    updateButtons();
}

void DashboardPage::triggerStop() {
    if (m_timer->isRunning()) {
        stopAndSave();
    }
}

void DashboardPage::addEntryWithMidnightSplit(TimeEntry entry) {
    if (entry.startTime.date() != entry.endTime.date()) {
        const QDateTime midnight(entry.startTime.date().addDays(1), QTime(0, 0, 0));

        TimeEntry part1 = entry;
        part1.id = m_nextEntryId++;
        part1.endTime = midnight;
        part1.durationSec = static_cast<int>(part1.startTime.secsTo(midnight));
        m_entries.append(part1);

        TimeEntry part2 = entry;
        part2.id = m_nextEntryId++;
        part2.startTime = midnight;
        part2.durationSec = entry.durationSec - part1.durationSec;
        m_entries.append(part2);
    } else {
        entry.id = m_nextEntryId++;
        m_entries.append(entry);
    }

    m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
    refreshTable();
}

bool DashboardPage::canDeleteTask(int taskId) const {
    if (m_timer->isRunning() && m_taskCombo->currentData().toInt() == taskId) {
        return false;
    }

    for (const TimeEntry& e : m_entries) {
        if (e.taskId == taskId) {
            return false;
        }
    }

    return true;
}

void DashboardPage::refreshCombo() {
    const int currentId = m_taskCombo->currentData().toInt();
    m_taskCombo->clear();

    for (const Task& t : m_tasks) {
        m_taskCombo->addItem(t.title, t.id);
    }

    const int index = m_taskCombo->findData(currentId);
    if (index >= 0) {
        m_taskCombo->setCurrentIndex(index);
    }
}

void DashboardPage::onEditTaskClicked() {
    if (m_timer->isRunning()) {
        QMessageBox::warning(this, "Таймер активен", "Остановите таймер, чтобы редактировать задачу.");
        return;
    }

    const int taskId = m_taskCombo->currentData().toInt();
    if (taskId == 0) return;

    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == taskId) {
            TaskDialog dlg(this);
            dlg.setTask(m_tasks[i]);

            if (dlg.exec() == QDialog::Accepted) {
                const Task updatedTask = dlg.getTask();
                m_tasks[i] = updatedTask;

                for (TimeEntry& entry : m_entries) {
                    if (entry.taskId == updatedTask.id) {
                        entry.taskTitle = updatedTask.title;
                        entry.category = updatedTask.category;
                    }
                }

                m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
                refreshCombo();
                refreshTable();
                updateTagFilter();
            }
            break;
        }
    }
}

void DashboardPage::onDeleteTaskClicked() {
    if (m_timer->isRunning()) {
        QMessageBox::warning(this, "Таймер активен", "Остановите таймер, чтобы удалить задачу.");
        return;
    }

    const int taskId = m_taskCombo->currentData().toInt();
    if (taskId == 0) return;

    if (!canDeleteTask(taskId)) {
        QMessageBox::warning(this, "Нельзя удалить",
                             "У этой задачи есть записи времени. Сначала удалите их или переназначьте.");
        return;
    }

    if (QMessageBox::question(this, "Удалить задачу", "Вы уверены, что хотите удалить эту задачу?") == QMessageBox::Yes) {
        for (int i = 0; i < m_tasks.size(); ++i) {
            if (m_tasks[i].id == taskId) {
                m_tasks.removeAt(i);
                m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
                refreshCombo();
                updateTagFilter();
                break;
            }
        }
    }
}

bool DashboardPage::startTaskById(int taskId) {
    const int index = m_taskCombo->findData(taskId);
    if (index >= 0) {
        m_taskCombo->setCurrentIndex(index);
        triggerStartPause();
        return true;
    }
    return false;
}

bool DashboardPage::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::MouseButtonPress) {
        if (obj->objectName() == "timerCard" || obj->objectName() == "tableCard") {
            if (m_table) {
                m_table->clearSelection();
                m_table->setCurrentIndex(QModelIndex());
                m_table->clearFocus();
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

int DashboardPage::parseDuration(const QString &timeStr) const {
    const QStringList parts = timeStr.split(':');
    if (parts.size() == 3) {
        return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
    }
    if (parts.size() == 2) {
        return parts[0].toInt() * 3600 + parts[1].toInt() * 60;
    }
    return 0;
}

void DashboardPage::importCSV() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Импорт CSV", "", "CSV файлы (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    int importedCount = 0;
    bool isFirstLine = true;

    while (!in.atEnd()) {
        QString line = in.readLine();

        if (isFirstLine) {
            isFirstLine = false;
            line.remove("\xEF\xBB\xBF");
            if (line.contains("Дата")) continue;
        }

        QStringList parts = line.split(';');
        if (parts.size() < 5) continue;

        for (QString &part : parts) {
            part = part.remove('"').trimmed();
        }

        const QString dateStr = parts[0];
        const QString taskTitle = parts[1];
        const QString category = parts[2].isEmpty() ? "Без категории" : parts[2];
        const int durationSec = parseDuration(parts[3]);
        const QString notes = parts[4];

        const QDate date = QDate::fromString(dateStr, "dd.MM.yyyy");
        if (!date.isValid() || taskTitle.isEmpty() || durationSec <= 0) continue;

        int taskId = -1;
        for (const Task &t : m_tasks) {
            if (t.title == taskTitle) {
                taskId = t.id;
                break;
            }
        }

        if (taskId == -1) {
            Task newTask;
            newTask.id = m_nextTaskId++;
            newTask.title = taskTitle;
            newTask.category = category;
            m_tasks.append(newTask);
            taskId = newTask.id;
        }

        TimeEntry entry;
        entry.id = m_nextEntryId++;
        entry.taskId = taskId;
        entry.taskTitle = taskTitle;
        entry.category = category;
        entry.durationSec = durationSec;
        entry.startTime = QDateTime(date, QTime(12, 0));
        entry.endTime = entry.startTime.addSecs(durationSec);
        entry.notes = notes;

        m_entries.append(entry);
        importedCount++;
    }

    file.close();

    if (importedCount > 0) {
        m_storage.save(m_tasks, m_nextTaskId, m_entries, m_nextEntryId);
        refreshCombo();
        refreshTable();
        updateTagFilter();
        QMessageBox::information(this, "Успех", QString("Успешно импортировано %1 записей!").arg(importedCount));
    } else {
        QMessageBox::warning(this, "Ошибка", "Не найдено корректных данных для импорта. Проверьте формат файла.");
    }
}

void DashboardPage::updateTagFilter() {
    const QString currentTag = m_tagFilterCombo->currentText();

    m_tagFilterCombo->blockSignals(true);
    m_tagFilterCombo->clear();
    m_tagFilterCombo->addItem("Все теги");

    QSet<QString> uniqueTags;
    for (const Task &t : m_tasks) {
        for (const QString &tag : t.tags) {
            uniqueTags.insert(tag);
        }
    }

    QStringList sortedTags = uniqueTags.values();
    sortedTags.sort();
    m_tagFilterCombo->addItems(sortedTags);

    const int index = m_tagFilterCombo->findText(currentTag);
    if (index >= 0) {
        m_tagFilterCombo->setCurrentIndex(index);
    }

    m_tagFilterCombo->blockSignals(false);
}

void DashboardPage::copySelectedEntries() {
    QModelIndexList selectedRows = m_table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) return;

    QString clipboardText = "Дата\tЗадача\tКатегория\tВремя\tЗаметки\n";
    clipboardText += "--------------------------------------------------------\n";

    std::sort(selectedRows.begin(), selectedRows.end(), [](const QModelIndex &a, const QModelIndex &b) {
        return a.row() < b.row();
    });

    for (const QModelIndex &index : selectedRows) {
        const int row = index.row();
        const QString date = m_table->item(row, 0)->text();
        const QString task = m_table->item(row, 1)->text();
        const QString cat = m_table->item(row, 2)->text();
        const QString time = m_table->item(row, 3)->text();
        const QString notes = m_table->item(row, 4)->text();

        clipboardText += QString("%1\t%2\t%3\t%4\t%5\n").arg(date, task, cat, time, notes);
    }

    QApplication::clipboard()->setText(clipboardText);
    QMessageBox::information(this, "Скопировано", QString("Скопировано записей: %1").arg(selectedRows.size()));
}
