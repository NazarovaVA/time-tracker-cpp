#include <QApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTimer>
#include <QtTest>
#include <QWidget>

#include "storage.h"
#include "task.h"
#include "timeentry.h"
#include "timer.h"

class TestTimeTracker : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void testTimerLifecycleAndFormatting();
    void testStorageSaveLoadAndBackup();
    void testStorageRejectsNewerSchemaVersion();
    void testMidnightSplitCalculation();
};

void TestTimeTracker::initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName("StudentTest");
    QCoreApplication::setApplicationName("TimeTrackerTest");
}

void TestTimeTracker::testTimerLifecycleAndFormatting() {
    Timer timer;
    QVERIFY(!timer.isRunning());
    QVERIFY(!timer.isPaused());
    QCOMPARE(timer.elapsedSeconds(), 0);
    QCOMPARE(timer.formatTime(true), QString("00:00:00"));
    QCOMPARE(timer.formatTime(false), QString("00:00"));

    // Проверка форматирования времени (1 час, 5 минут, 9 секунд = 3909 с)
    timer.setElapsedSeconds(3909);
    QCOMPARE(timer.elapsedSeconds(), 3909);
    QCOMPARE(timer.formatTime(true), QString("01:05:09"));
    QCOMPARE(timer.formatTime(false), QString("01:05"));

    // Проверка переходов состояний: Старт -> Пауза -> Продолжить -> Стоп
    timer.start();
    QVERIFY(timer.isRunning());
    QVERIFY(!timer.isPaused());

    timer.pause();
    QVERIFY(timer.isRunning());
    QVERIFY(timer.isPaused());

    timer.resume();
    QVERIFY(timer.isRunning());
    QVERIFY(!timer.isPaused());

    timer.stop();
    QVERIFY(!timer.isRunning());
    QVERIFY(!timer.isPaused());
    QCOMPARE(timer.elapsedSeconds(), 0);
}

void TestTimeTracker::testStorageSaveLoadAndBackup() {
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir(dataDir).removeRecursively();

    Storage storage;

    Task task;
    task.id = 1;
    task.title = "Лабораторная работа по ТИП";
    task.category = "Учёба";
    task.tags = {"вуз", "C++"};

    TimeEntry entry;
    entry.id = 10;
    entry.taskId = 1;
    entry.taskTitle = task.title;
    entry.category = task.category;
    entry.startTime = QDateTime(QDate(2026, 12, 10), QTime(10, 0, 0));
    entry.endTime = QDateTime(QDate(2026, 12, 10), QTime(11, 30, 0));
    entry.durationSec = 5400;
    entry.notes = "Настройка CMake и тестов";

    // Первое сохранение (создаёт timetracker.json)
    QVERIFY(storage.save({task}, 2, {entry}, 11));
    QVERIFY(QFile::exists(dataDir + "/timetracker.json"));

    // Второе сохранение (создаёт резервную копию timetracker.json.bak)
    QVERIFY(storage.save({task}, 2, {entry}, 11));
    QVERIFY(QFile::exists(dataDir + "/timetracker.json.bak"));

    // Чтение данных и сверка полей
    QVector<Task> loadedTasks;
    QVector<TimeEntry> loadedEntries;
    int nextTaskId = 0;
    int nextEntryId = 0;

    QVERIFY(storage.load(loadedTasks, nextTaskId, loadedEntries, nextEntryId));
    QCOMPARE(nextTaskId, 2);
    QCOMPARE(nextEntryId, 11);
    QCOMPARE(loadedTasks.size(), 1);
    QCOMPARE(loadedTasks[0].title, QString("Лабораторная работа по ТИП"));
    QCOMPARE(loadedTasks[0].tags.size(), 2);
    QCOMPARE(loadedEntries.size(), 1);
    QCOMPARE(loadedEntries[0].durationSec, 5400);
    QCOMPARE(loadedEntries[0].notes, QString("Настройка CMake и тестов"));
}

void TestTimeTracker::testStorageRejectsNewerSchemaVersion() {
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    const QString filePath = dataDir + "/timetracker.json";

    QJsonObject futureRoot;
    futureRoot["schemaVersion"] = 99;
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(futureRoot).toJson());
    file.close();

    // Автоматически закрываем модальное окно QMessageBox через 100 мс, чтобы тест не ждал клика
    QTimer::singleShot(100, []() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });

    Storage storage;
    QVector<Task> tasks;
    QVector<TimeEntry> entries;
    int nextTaskId = 1;
    int nextEntryId = 1;

    QVERIFY(!storage.load(tasks, nextTaskId, entries, nextEntryId));
}

void TestTimeTracker::testMidnightSplitCalculation() {
    const QDateTime start(QDate(2026, 12, 13), QTime(23, 30, 0));
    const QDateTime end(QDate(2026, 12, 14), QTime(0, 45, 0));
    const int totalDuration = static_cast<int>(start.secsTo(end));

    QVERIFY(start.date() != end.date());
    const QDateTime midnight(start.date().addDays(1), QTime(0, 0, 0));
    const int part1Sec = static_cast<int>(start.secsTo(midnight));
    const int part2Sec = totalDuration - part1Sec;

    QCOMPARE(part1Sec, 1800);
    QCOMPARE(part2Sec, 2700);
}

QTEST_MAIN(TestTimeTracker)
#include "test_timetracker.moc"
