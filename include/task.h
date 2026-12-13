#ifndef TASK_H
#define TASK_H

#include <QString>
#include <QVector>

/**
 * @brief Модель задачи для отслеживания времени.
 */
struct Task {
    int id = 0;               ///< Уникальный идентификатор задачи
    QString title;            ///< Название задачи
    QString category;         ///< Категория (например, "Работа", "Учёба")
    QVector<QString> tags;    ///< Список тегов задачи
};

#endif // TASK_H
