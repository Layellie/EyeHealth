#include "BreakScheduler.h"
#include <QTimer>
#include <algorithm>

namespace {
constexpr qint64 kSleepGapMs = 90'000;
constexpr int kTickIntervalMs = 1000;
constexpr int kSuppressedPollIntervalMs = 3000;
}

BreakScheduler::BreakScheduler(QObject *parent)
    : QObject(parent), m_timer(new QTimer(this)) {
    m_monoClock.start();
    m_timer->setInterval(kTickIntervalMs);
    m_timer->setTimerType(Qt::VeryCoarseTimer);
    connect(m_timer, &QTimer::timeout, this, &BreakScheduler::tick);
}

qint64 BreakScheduler::now() const {
    return m_nowMs ? m_nowMs() : m_monoClock.elapsed();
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
void BreakScheduler::setPreBreakActive(bool active) {
    if (m_preBreakActive == active) return;
    m_preBreakActive = active;
    emit preBreakWarningChanged();
}
void BreakScheduler::resetClockAnchor() {
    m_lastTickMs = now();
    m_hasLastTick = true;
    m_accumMs = 0;
}

void BreakScheduler::setWorkDuration(int seconds) {
    seconds = std::max(1, seconds);
    m_workSec = seconds;
    if (m_state == State::Working) {
        m_phaseTotalSec = seconds;
        setPreBreakActive(false);
        setRemaining(seconds);
        if (m_timer->isActive()) {
            resetClockAnchor();
            m_timer->start();
        }
    }
}
void BreakScheduler::setBreakDuration(int seconds) {
    seconds = std::max(1, seconds);
    m_breakSec = seconds;
    if (m_state == State::OnBreak) {
        m_phaseTotalSec = seconds;
        if (m_remaining > seconds) setRemaining(seconds);
    }
}
void BreakScheduler::setBehavior(FullscreenBehavior b) { m_behavior = b; }
void BreakScheduler::setFullscreenCheck(std::function<bool()> fn) { m_isFullscreen = std::move(fn); }
void BreakScheduler::setIdleSecondsCheck(std::function<int()> fn) { m_idleSeconds = std::move(fn); }
void BreakScheduler::setIdleThresholdSeconds(int seconds) { m_idleThresholdSec = std::max(0, seconds); }
void BreakScheduler::setPreBreakWarningSeconds(int seconds) {
    m_preBreakWarnSec = std::max(0, seconds);
    if (m_preBreakWarnSec == 0)
        setPreBreakActive(false);
}
void BreakScheduler::setClock(std::function<qint64()> nowMs) { m_nowMs = std::move(nowMs); }

void BreakScheduler::start() {
    m_phaseTotalSec = m_workSec;
    setPreBreakActive(false);
    setState(State::Working);
    setRemaining(m_workSec);
    resetClockAnchor();
    m_timer->setInterval(kTickIntervalMs);
    m_timer->start();
}
void BreakScheduler::pause() {
    if (m_state == State::Paused) return;
    m_beforePause = m_state;
    setPreBreakActive(false);
    m_timer->stop();
    setState(State::Paused);
}
void BreakScheduler::resume() {
    if (m_state != State::Paused) return;
    resetClockAnchor();
    setState(m_beforePause);
    m_timer->setInterval(m_state == State::Suppressed ? kSuppressedPollIntervalMs : kTickIntervalMs);
    m_timer->start();
}
void BreakScheduler::skipBreak() { postpone(m_workSec); }
void BreakScheduler::postpone(int seconds) {
    const bool fromPreBreak = (m_state == State::Working && m_preBreakActive);
    if (m_state != State::OnBreak && m_state != State::Suppressed && !fromPreBreak) return;
    seconds = std::max(1, seconds);
    const bool wasBreak = (m_state == State::OnBreak);
    m_phaseTotalSec = seconds;
    setPreBreakActive(false);
    setState(State::Working);
    setRemaining(seconds);
    resetClockAnchor();
    m_timer->setInterval(kTickIntervalMs);
    if (m_timer->isActive()) m_timer->start();
    if (wasBreak) emit breakEnded();
}
void BreakScheduler::beginBreakNow() {
    if (m_state == State::Working || m_state == State::Suppressed) beginBreak();
}
void BreakScheduler::onSessionLocked() {
    if (m_sessionLocked) return;
    m_sessionLocked = true;
    m_lockStartMs = now();
    setPreBreakActive(false);
    if (m_state == State::OnBreak)
        endBreak(false);
    m_timer->stop();
}
void BreakScheduler::onSessionUnlocked() {
    if (!m_sessionLocked) return;
    m_sessionLocked = false;
    if (m_state == State::Paused) return;
    const qint64 lockedSec = std::max<qint64>(0, (now() - m_lockStartMs) / 1000);
    if (lockedSec >= m_breakSec && (m_state == State::Working || m_state == State::Suppressed)) {
        m_phaseTotalSec = m_workSec;
        setPreBreakActive(false);
        setState(State::Working);
        setRemaining(m_workSec);
    }
    resetClockAnchor();
    m_timer->setInterval(m_state == State::Suppressed ? kSuppressedPollIntervalMs : kTickIntervalMs);
    m_timer->start();
}
void BreakScheduler::onSystemResumed() {
    if (m_state == State::Paused) return;
    setPreBreakActive(false);
    if (m_state == State::OnBreak) {
        endBreak(false);
        if (m_sessionLocked) m_timer->stop();
        return;
    }
    m_phaseTotalSec = m_workSec;
    setState(State::Working);
    setRemaining(m_workSec);
    resetClockAnchor();
    m_timer->setInterval(kTickIntervalMs);
    if (!m_sessionLocked)
        m_timer->start();
}
void BreakScheduler::beginBreak() {
    m_phaseTotalSec = m_breakSec;
    setPreBreakActive(false);
    setState(State::OnBreak);
    setRemaining(m_breakSec);
    resetClockAnchor();
    m_timer->setInterval(kTickIntervalMs);
    if (m_timer->isActive()) m_timer->start();
    emit breakStarted();
}
void BreakScheduler::endBreak(bool completed) {
    m_phaseTotalSec = m_workSec;
    setPreBreakActive(false);
    setState(State::Working);
    setRemaining(m_workSec);
    resetClockAnchor();
    m_timer->setInterval(kTickIntervalMs);
    if (m_timer->isActive()) m_timer->start();
    emit breakEnded();
    if (completed) emit breakCompleted();
}
void BreakScheduler::enterSuppressed() {
    setPreBreakActive(false);
    setState(State::Suppressed);
    m_timer->setInterval(kSuppressedPollIntervalMs);
    if (m_timer->isActive()) m_timer->start();
}

void BreakScheduler::tick() {
    if (m_state == State::Paused || m_sessionLocked) return;

    const qint64 t = now();
    const qint64 delta = m_hasLastTick ? std::max<qint64>(0, t - m_lastTickMs) : 0;
    m_lastTickMs = t;
    m_hasLastTick = true;

    if (delta > kSleepGapMs) {
        m_accumMs = 0;
        setPreBreakActive(false);
        if (m_state == State::Working) {
            m_phaseTotalSec = m_workSec;
            setRemaining(m_workSec);
        } else if (m_state == State::OnBreak) {
            endBreak(false);
        } else if (m_state == State::Suppressed) {
            m_phaseTotalSec = m_workSec;
            setState(State::Working);
            setRemaining(m_workSec);
            m_timer->setInterval(kTickIntervalMs);
            if (m_timer->isActive()) m_timer->start();
        }
        return;
    }

    if (m_idleThresholdSec > 0 && m_idleSeconds &&
        (m_state == State::Working || m_state == State::Suppressed) &&
        m_idleSeconds() >= m_idleThresholdSec) {
        m_accumMs = 0;
        m_phaseTotalSec = m_workSec;
        setPreBreakActive(false);
        if (m_state == State::Suppressed) {
            setState(State::Working);
            m_timer->setInterval(kTickIntervalMs);
            if (m_timer->isActive()) m_timer->start();
        }
        setRemaining(m_workSec);
        return;
    }

    if (m_state == State::Suppressed) {
        if (!fullscreenActive()) beginBreak();
        return;
    }

    m_accumMs += delta;
    const int elapsedSec = static_cast<int>(m_accumMs / 1000);
    m_accumMs %= 1000;
    if (elapsedSec <= 0) return;

    switch (m_state) {
    case State::Working:
        setRemaining(std::max(0, m_remaining - elapsedSec));
        if (m_remaining <= 0) {
            if (!fullscreenActive() || m_behavior == FullscreenBehavior::ShowAnyway) {
                beginBreak();
            } else {
                if (m_behavior == FullscreenBehavior::SoundOnly) emit chimeRequested();
                enterSuppressed();
            }
        } else if (m_preBreakWarnSec > 0 && m_remaining <= m_preBreakWarnSec && !m_preBreakActive) {
            if (!fullscreenActive() || m_behavior == FullscreenBehavior::ShowAnyway)
                setPreBreakActive(true);
        }
        break;
    case State::OnBreak:
        setRemaining(std::max(0, m_remaining - elapsedSec));
        if (m_remaining <= 0) endBreak(true);
        break;
    case State::Suppressed:
    case State::Paused:
        break;
    }
}
