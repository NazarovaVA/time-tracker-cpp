#ifndef TIMER_H
#define TIMER_H

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

/**
 * @brief Высокоточный таймер отслеживания времени работы над задачей.
 *
 * Использует QElapsedTimer для точного замера интервалов без накопления погрешности
 * и QTimer для периодического обновления пользовательского интерфейса.
 */
class Timer : public QObject {
    Q_OBJECT

public:
    explicit Timer(QObject *parent = nullptr);

    void start();
    void pause();
    void resume();
    void stop();
    void reset();

    bool isRunning() const;
    bool isPaused() const;
    int elapsedSeconds() const;
    QString formatTime(bool withSeconds = true) const;
    void setElapsedSeconds(int seconds);

signals:
    void tick(int seconds);
    void stateChanged();

private:
    QTimer *m_uiTimer = nullptr;
    QElapsedTimer m_elapsed;
    qint64 m_accumulatedMs = 0;
    bool m_running = false;
    bool m_paused = false;
};

#endif // TIMER_H
