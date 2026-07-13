#include "BreakScheduler.h"
#include <QTimer>

namespace { constexpr qint64 kSleepGapMs = 90'000; }

BreakScheduler::BreakScheduler(QObject *parent)
    : QObject(parent), m_timer(new QTimer(this)) {
    m_timer->setInterval(1000);
    m_timer->setTimerType(Qt::VeryCoarseTimer);
    connect(m_timer, &QTimer::timeout, this, &BreakScheduler::tick);
}

qint64 BreakScheduler::now() const {
    return m_nowMs ? m_nowMs() : QDateTime::currentMSecsSinceEpoch();
}
bool BreakScheduler::fullscreenActive() const {
    return m_isFullscreen && m_isFullscreen();
}
void BreakScheduler::setState(State s) {
    if (m_state == s) return;
    m_state = s;
    emit stateChanged();
}
void BreakScheduler::setRemaining(int r) {
    if (m_remaining == r) return;
    m_remaining = r;
    emit remainingChanged();
}

void BreakScheduler::setWorkDuration(int seconds) {
    m_workSec = seconds;
    if (m_state == State::Working) setRemaining(seconds);
}
void BreakScheduler::setBreakDuration(int seconds) {
    m_breakSec = seconds;
    if (m_state == State::OnBreak && m_remaining > seconds) setRemaining(seconds);
}
void BreakScheduler::setBehavior(FullscreenBehavior b) { m_behavior = b; }
void BreakScheduler::setFullscreenCheck(std::function<bool()> fn) { m_isFullscreen = std::move(fn); }
void BreakScheduler::setClock(std::function<qint64()> nowMs) { m_nowMs = std::move(nowMs); }

void BreakScheduler::start() {
    setState(State::Working);
    setRemaining(m_workSec);
    m_lastTickMs = now();
    m_timer->start();
}
void BreakScheduler::pause() {
    if (m_state == State::Paused) return;
    m_beforePause = m_state;
    setState(State::Paused);
}
void BreakScheduler::resume() {
    if (m_state != State::Paused) return;
    setState(m_beforePause);
}
void BreakScheduler::skipBreak() { postpone(m_workSec); }
void BreakScheduler::postpone(int seconds) {
    if (m_state != State::OnBreak && m_state != State::Suppressed) return;
    const bool wasBreak = (m_state == State::OnBreak);
    setState(State::Working);
    setRemaining(seconds);
    if (wasBreak) emit breakEnded();
}
void BreakScheduler::beginBreakNow() {
    if (m_state == State::Working || m_state == State::Suppressed) beginBreak();
}
void BreakScheduler::beginBreak() {
    setState(State::OnBreak);
    setRemaining(m_breakSec);
    emit breakStarted();
}
void BreakScheduler::endBreak() {
    setState(State::Working);
    setRemaining(m_workSec);
    emit breakEnded();
}

void BreakScheduler::tick() {
    const qint64 t = now();
    if (m_lastTickMs > 0 && t - m_lastTickMs > kSleepGapMs) {
        if (m_state == State::Working) setRemaining(m_workSec);
        else if (m_state == State::OnBreak) endBreak();
    }
    m_lastTickMs = t;

    switch (m_state) {
    case State::Working:
        setRemaining(m_remaining - 1);
        if (m_remaining <= 0) {
            if (!fullscreenActive() || m_behavior == FullscreenBehavior::ShowAnyway) {
                beginBreak();
            } else {
                if (m_behavior == FullscreenBehavior::SoundOnly) emit chimeRequested();
                setState(State::Suppressed);
            }
        }
        break;
    case State::OnBreak:
        setRemaining(m_remaining - 1);
        if (m_remaining <= 0) endBreak();
        break;
    case State::Suppressed:
        if (!fullscreenActive()) beginBreak();
        break;
    case State::Paused:
        break;
    }
}
