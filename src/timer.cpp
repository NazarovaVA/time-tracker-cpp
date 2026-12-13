#include "timer.h"

Timer::Timer(QObject *parent)
    : QObject(parent)
    , m_uiTimer(new QTimer(this))
{
    m_uiTimer->setTimerType(Qt::PreciseTimer);
    m_uiTimer->setInterval(1000);

    connect(m_uiTimer, &QTimer::timeout, this, [this]() {
        emit tick(elapsedSeconds());
    });
}

void Timer::start() {
    if (m_running) return;

    m_running = true;
    m_paused = false;
    m_elapsed.start();
    m_uiTimer->start();

    emit stateChanged();
}

void Timer::pause() {
    if (!m_running || m_paused) return;

    m_accumulatedMs += m_elapsed.elapsed();
    m_elapsed.invalidate();
    m_paused = true;
    m_uiTimer->stop();

    emit stateChanged();
}

void Timer::resume() {
    if (!m_running || !m_paused) return;

    m_paused = false;
    m_elapsed.restart();
    m_uiTimer->start();

    emit stateChanged();
}

void Timer::stop() {
    if (!m_running) return;

    m_running = false;
    m_paused = false;
    m_accumulatedMs = 0;
    m_elapsed.invalidate();
    m_uiTimer->stop();

    emit stateChanged();
    emit tick(0);
}

void Timer::reset() {
    stop();
}

int Timer::elapsedSeconds() const {
    qint64 ms = m_accumulatedMs;
    if (m_running && !m_paused) {
        ms += m_elapsed.elapsed();
    }
    return static_cast<int>(ms / 1000);
}

QString Timer::formatTime(bool withSeconds) const {
    const int totalSec = elapsedSeconds();
    const int hours = totalSec / 3600;
    const int minutes = (totalSec % 3600) / 60;

    if (withSeconds) {
        const int seconds = totalSec % 60;
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }

    return QString("%1:%2")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'));
}

bool Timer::isRunning() const {
    return m_running;
}

bool Timer::isPaused() const {
    return m_paused;
}

void Timer::setElapsedSeconds(int seconds) {
    m_accumulatedMs = static_cast<qint64>(seconds) * 1000;
    emit tick(elapsedSeconds());
}
