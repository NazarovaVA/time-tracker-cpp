#ifndef STORAGE_H
#define STORAGE_H

#include <QString>
#include <QVector>

#include "task.h"
#include "timeentry.h"

/**
 * @brief Модуль постоянного хранения данных приложения в формате JSON.
 *
 * Обеспечивает атомарную запись через QSaveFile, создание резервной копии (.bak)
 * перед перезаписью и проверку совместимости версий структуры файла.
 */
class Storage {
public:
    Storage();

    bool load(QVector<Task>& tasks, int& nextTaskId, QVector<TimeEntry>& entries, int& nextEntryId);
    bool save(const QVector<Task>& tasks, int nextTaskId, const QVector<TimeEntry>& entries, int nextEntryId);

private:
    QString m_filePath;
    static constexpr int CURRENT_SCHEMA_VERSION = 1;
};

#endif // STORAGE_H
