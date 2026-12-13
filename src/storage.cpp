#include "storage.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMessageBox>
#include <QSaveFile>
#include <QStandardPaths>

Storage::Storage() {
    // Сохраняем данные в системную директорию профиля пользователя (AppData)
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_filePath = dir + "/timetracker.json";
}

bool Storage::load(QVector<Task>& tasks, int& nextTaskId, QVector<TimeEntry>& entries, int& nextEntryId) {
    QFile file(m_filePath);
    if (!file.exists()) {
        return true; // Первый запуск — файла ещё нет, это штатная ситуация
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "Ошибка чтения JSON:" << parseError.errorString();
        return false;
    }

    const QJsonObject root = doc.object();

    // Проверка совместимости версии схемы данных
    const int fileVersion = root.value("schemaVersion").toInt(1);
    if (fileVersion > CURRENT_SCHEMA_VERSION) {
        qWarning() << "Файл создан более новой версией программы!";
        QMessageBox::warning(nullptr, "Ошибка версии",
                             "Файл данных был создан более новой версией Time Tracker.\n"
                             "Пожалуйста, обновите программу, чтобы избежать потери данных.");
        return false;
    }

    nextTaskId = root.value("nextTaskId").toInt(1);
    nextEntryId = root.value("nextEntryId").toInt(1);

    // Загрузка списка задач
    tasks.clear();
    const QJsonArray tasksArray = root.value("tasks").toArray();
    for (const QJsonValue& val : tasksArray) {
        const QJsonObject obj = val.toObject();
        Task t;
        t.id = obj.value("id").toInt();
        t.title = obj.value("title").toString();
        t.category = obj.value("category").toString();
        for (const QJsonValue& tagVal : obj.value("tags").toArray()) {
            t.tags.append(tagVal.toString());
        }
        tasks.append(t);
    }

    // Загрузка истории записей времени
    entries.clear();
    const QJsonArray entriesArray = root.value("entries").toArray();
    for (const QJsonValue& val : entriesArray) {
        const QJsonObject obj = val.toObject();
        TimeEntry e;
        e.id = obj.value("id").toInt();
        e.taskId = obj.value("taskId").toInt();
        e.taskTitle = obj.value("taskTitle").toString();
        e.category = obj.value("category").toString();
        e.startTime = QDateTime::fromString(obj.value("startTime").toString(), Qt::ISODate);
        e.endTime = QDateTime::fromString(obj.value("endTime").toString(), Qt::ISODate);
        e.durationSec = obj.value("durationSec").toInt();
        e.notes = obj.value("notes").toString();
        entries.append(e);
    }

    return true;
}

bool Storage::save(const QVector<Task>& tasks, int nextTaskId, const QVector<TimeEntry>& entries, int nextEntryId) {
    // Создаём резервную копию перед перезаписью
    if (QFile::exists(m_filePath)) {
        QFile::remove(m_filePath + ".bak");
        QFile::copy(m_filePath, m_filePath + ".bak");
    }

    QJsonObject root;
    root["schemaVersion"] = CURRENT_SCHEMA_VERSION;
    root["nextTaskId"] = nextTaskId;
    root["nextEntryId"] = nextEntryId;

    // Сериализация задач
    QJsonArray tasksArray;
    for (const Task& t : tasks) {
        QJsonObject obj;
        obj["id"] = t.id;
        obj["title"] = t.title;
        obj["category"] = t.category;

        QJsonArray tagsArray;
        for (const QString& tag : t.tags) {
            tagsArray.append(tag);
        }
        obj["tags"] = tagsArray;
        tasksArray.append(obj);
    }
    root["tasks"] = tasksArray;

    // Сериализация записей времени
    QJsonArray entriesArray;
    for (const TimeEntry& e : entries) {
        QJsonObject obj;
        obj["id"] = e.id;
        obj["taskId"] = e.taskId;
        obj["taskTitle"] = e.taskTitle;
        obj["category"] = e.category;
        obj["startTime"] = e.startTime.toString(Qt::ISODate);
        obj["endTime"] = e.endTime.toString(Qt::ISODate);
        obj["durationSec"] = e.durationSec;
        obj["notes"] = e.notes;
        entriesArray.append(obj);
    }
    root["entries"] = entriesArray;

    // Атомарная запись через QSaveFile
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}
