#ifndef TIMEENTRY_H
#define TIMEENTRY_H

#include <QDateTime>
#include <QString>

/**
 * @brief Модель записи о затраченном времени (сессии работы над задачей).
 */
struct TimeEntry {
    int id = 0;               ///< Уникальный идентификатор записи
    int taskId = 0;           ///< Идентификатор связанной задачи
    QString taskTitle;        ///< Название задачи на момент записи
    QString category;         ///< Категория задачи
    QDateTime startTime;      ///< Дата и время начала сессии
    QDateTime endTime;        ///< Дата и время окончания сессии
    int durationSec = 0;      ///< Длительность сессии в секундах
    QString notes;            ///< Комментарий или заметка к сессии
};

#endif // TIMEENTRY_H
