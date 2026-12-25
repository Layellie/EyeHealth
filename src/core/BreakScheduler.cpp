#include "BreakScheduler.h"
#include <QTimer>
#include <algorithm>

namespace {
constexpr qint64 kSleepGapMs = 90'000;
constexpr int kTickIntervalMs = 1000;
constexpr int kSuppressedPollIntervalMs = 3000;
constexpr qint64 kMaxPausePollMs = 60'000;
constexpr int kMinRemainingAfterChangeSec = 30;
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
bool BreakScheduler::busy() const {
    return m_isBusy && m_isBusy();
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
void BreakScheduler::restartTimer(int intervalMs) {
    m_timer->setInterval(intervalMs);
    if (m_timer->isActive()) m_timer->start();
}
// Starts the timer unless the current state has nothing to count.
void BreakScheduler::runTimer() {
    if (!m_sessionLocked && m_state != State::Paused && m_state != State::OffHours)
        m_timer->start();
}
// Puts the scheduler at the beginning of a full work period. Callers decide whether the timer runs.
void BreakScheduler::startWorkPeriod() {
    m_phaseTotalSec = m_workSec;
    m_workedSec = 0;
    setPreBreakActive(false);
    setState(m_offHours ? State::OffHours : State::Working);
    setRemaining(m_workSec);
    resetClockAnchor();
    restartTimer(kTickIntervalMs);
    if (m_offHours) m_timer->stop();
}

int BreakScheduler::secondsUntilMorning(const QDateTime &now) {
    const QDate day = now.time().hour() < 4 ? now.date() : now.date().addDays(1);
    return static_cast<int>(now.secsTo(QDateTime(day, QTime(6, 0))));
}

void BreakScheduler::setWorkDuration(int seconds) {
    seconds = std::max(1, seconds);
    // A postponed break keeps its own countdown; only a regular work period is resized.
    const bool regularPeriod = m_phaseTotalSec == m_workSec;
    m_workSec = seconds;
    const State phase = m_state == State::Paused ? m_beforePause : m_state;
    if (!regularPeriod || (phase != State::Working && phase != State::OffHours)) return;
    m_phaseTotalSec = seconds;
    setPreBreakActive(false);
    // Time already worked still counts, but never drop the user straight into a break.
    setRemaining(std::max(seconds - m_workedSec, std::min(seconds, kMinRemainingAfterChangeSec)));
}
void BreakScheduler::setBreakDuration(int seconds) {
    seconds = std::max(1, seconds);
    m_breakSec = seconds;
    if (m_state == State::OnBreak && !m_longBreak) {
        m_phaseTotalSec = seconds;
        if (m_remaining > seconds) setRemaining(seconds);
    }
}
void BreakScheduler::setBehavior(FullscreenBehavior b) { m_behavior = b; }
void BreakScheduler::setFullscreenCheck(std::function<bool()> fn) { m_isFullscreen = std::move(fn); }
void BreakScheduler::setBusyCheck(std::function<bool()> fn) { m_isBusy = std::move(fn); }
void BreakScheduler::setOffHours(bool offHours) {
    if (m_offHours == offHours) return;
    m_offHours = offHours;
    if (m_state == State::OnBreak || m_state == State::Paused) return;
    startWorkPeriod();
    runTimer();
}
void BreakScheduler::setIdleSecondsCheck(std::function<int()> fn) { m_idleSeconds = std::move(fn); }
void BreakScheduler::setIdleThresholdSeconds(int seconds) { m_idleThresholdSec = std::max(0, seconds); }
void BreakScheduler::setPreBreakWarningSeconds(int seconds) {
    m_preBreakWarnSec = std::max(0, seconds);
    if (m_preBreakWarnSec == 0)
        setPreBreakActive(false);
}
void BreakScheduler::setLongBreak(int everyCompleted, int seconds) {
    m_longBreakEvery = std::max(0, everyCompleted);
    m_longBreakSec = std::max(1, seconds);
    if (m_longBreakEvery == 0) m_completedShortBreaks = 0;
    emit longBreakProgressChanged();
}
int BreakScheduler::shortBreaksUntilLong() const {
    return m_longBreakEvery == 0 ? -1 : std::max(0, m_longBreakEvery - m_completedShortBreaks);
}
bool BreakScheduler::isLongBreakDue() const {
    return m_longBreakEvery > 0 && m_completedShortBreaks >= m_longBreakEvery;
}
void BreakScheduler::setCompletedShortBreaks(int count) {
    if (m_completedShortBreaks == count) return;
    m_completedShortBreaks = count;
    emit longBreakProgressChanged();
}
void BreakScheduler::setClock(std::function<qint64()> nowMs) { m_nowMs = std::move(nowMs); }

void BreakScheduler::start() {
    m_pauseDeadlineMs = -1;
    startWorkPeriod();
    runTimer();
}
void BreakScheduler::pause() {
    if (m_state == State::Paused) return;
    m_beforePause = m_state;
    m_pauseDeadlineMs = -1;
    setPreBreakActive(false);
    m_timer->stop();
    setState(State::Paused);
}
// Pauses and resumes on its own with a fresh work period. Calling it while paused changes the deadline.
void BreakScheduler::pauseFor(int seconds) {
    pause();
    m_pauseDeadlineMs = now() + static_cast<qint64>(std::max(1, seconds)) * 1000;
    armPauseTimer();
}
void BreakScheduler::armPauseTimer() {
    if (m_sessionLocked) return;
    // Coarse polling keeps the process idle and still catches up after sleep.
    const qint64 left = std::max<qint64>(1, m_pauseDeadlineMs - now());
    m_timer->setInterval(static_cast<int>(std::min(left, kMaxPausePollMs)));
    m_timer->start();
}
void BreakScheduler::finishTimedPauseIfDue() {
    if (!timedPauseActive() || m_sessionLocked) return;
    if (now() < m_pauseDeadlineMs) armPauseTimer();
    else start();
}
void BreakScheduler::resume() {
    if (m_state != State::Paused) return;
    // Working hours may have started or ended during the pause.
    if (m_beforePause == State::OffHours || (m_offHours && m_beforePause != State::OnBreak)) {
        start();
        return;
    }
    m_pauseDeadlineMs = -1;
    resetClockAnchor();
    setState(m_beforePause);
    m_timer->setInterval(m_state == State::Suppressed ? kSuppressedPollIntervalMs : kTickIntervalMs);
    m_timer->start();
}
void BreakScheduler::skipBreak() {
    // A skipped long break starts the cycle over, otherwise it would come back every time.
    if (longBreakActive()) setCompletedShortBreaks(0);
    if (m_state == State::OnBreak) endBreak(false);
    else postpone(m_workSec);
}
void BreakScheduler::postpone(int seconds) {
    const bool fromPreBreak = (m_state == State::Working && m_preBreakActive);
    if (m_state != State::OnBreak && m_state != State::Suppressed && !fromPreBreak) return;
    seconds = std::max(1, seconds);
    const bool wasBreak = (m_state == State::OnBreak);
    m_phaseTotalSec = seconds;
    m_workedSec = 0;
    setPreBreakActive(false);
    setState(State::Working);
    setRemaining(seconds);
    resetClockAnchor();
    restartTimer(kTickIntervalMs);
    if (wasBreak) emit breakEnded();
}
void BreakScheduler::beginBreakNow() {
    if (m_state == State::OnBreak || m_state == State::Paused) return;
    beginBreak();
    runTimer(); // it was stopped when called outside working hours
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
    if (m_state == State::Paused) {
        finishTimedPauseIfDue();
        return;
    }
    const qint64 lockedSec = std::max<qint64>(0, (now() - m_lockStartMs) / 1000);
    if (lockedSec >= m_longBreakSec) setCompletedShortBreaks(0);
    if (lockedSec >= m_breakSec && (m_state == State::Working || m_state == State::Suppressed)) {
        startWorkPeriod();
    }
    resetClockAnchor();
    m_timer->setInterval(m_state == State::Suppressed ? kSuppressedPollIntervalMs : kTickIntervalMs);
    runTimer();
}
void BreakScheduler::onSystemResumed() {
    if (m_state == State::Paused) {
        finishTimedPauseIfDue();
        return;
    }
    setCompletedShortBreaks(0);
    setPreBreakActive(false);
    if (m_state == State::OnBreak) {
        endBreak(false);
        if (m_sessionLocked) m_timer->stop();
        return;
    }
    startWorkPeriod();
    runTimer();
}
void BreakScheduler::beginBreak() {
    m_longBreak = isLongBreakDue();
    m_phaseTotalSec = m_longBreak ? m_longBreakSec : m_breakSec;
    setPreBreakActive(false);
    setState(State::OnBreak);
    setRemaining(m_phaseTotalSec);
    resetClockAnchor();
    restartTimer(kTickIntervalMs);
    emit breakStarted();
}
void BreakScheduler::endBreak(bool completed) {
    if (completed && m_longBreakEvery > 0)
        setCompletedShortBreaks(m_longBreak ? 0 : m_completedShortBreaks + 1);
    startWorkPeriod();
    emit breakEnded();
    if (completed) emit breakCompleted();
}
void BreakScheduler::enterSuppressed() {
    setPreBreakActive(false);
    setState(State::Suppressed);
    restartTimer(kSuppressedPollIntervalMs);
}

void BreakScheduler::tick() {
    if (m_state == State::Paused) {
        finishTimedPauseIfDue();
        return;
    }
    if (m_sessionLocked || m_state == State::OffHours) return;

    const qint64 t = now();
    const qint64 delta = m_hasLastTick ? std::max<qint64>(0, t - m_lastTickMs) : 0;
    m_lastTickMs = t;
    m_hasLastTick = true;

    if (delta > kSleepGapMs) {
        setCompletedShortBreaks(0);
        if (m_state == State::OnBreak) endBreak(false);
        else startWorkPeriod();
        return;
    }

    if (m_idleThresholdSec > 0 && m_idleSeconds &&
        (m_state == State::Working || m_state == State::Suppressed) &&
        m_idleSeconds() >= m_idleThresholdSec) {
        startWorkPeriod();
        return;
    }

    if (m_state == State::Suppressed) {
        const bool heldByBusy = busy();
        if (!heldByBusy && !fullscreenActive()) {
            beginBreak();
        } else if (m_heldByBusy != heldByBusy) {
            m_heldByBusy = heldByBusy;
            emit stateChanged(); // the reason shown to the user changed
        }
        return;
    }

    m_accumMs += delta;
    const int elapsedSec = static_cast<int>(m_accumMs / 1000);
    m_accumMs %= 1000;
    if (elapsedSec <= 0) return;

    switch (m_state) {
    case State::Working:
        m_workedSec += elapsedSec;
        setRemaining(std::max(0, m_remaining - elapsedSec));
        if (m_remaining <= 0) {
            if (!holdBreak()) {
                beginBreak();
            } else {
                m_heldByBusy = busy();
                // No sound during a call: the other side would hear it too.
                if (!m_heldByBusy && m_behavior == FullscreenBehavior::SoundOnly) emit chimeRequested();
                enterSuppressed();
            }
        } else {
            if (m_preBreakWarnSec > 0 && m_remaining <= m_preBreakWarnSec && !m_preBreakActive && !holdBreak())
                setPreBreakActive(true);
            emit workSecondsElapsed(elapsedSec);
        }
        break;
    case State::OnBreak:
        setRemaining(std::max(0, m_remaining - elapsedSec));
        if (m_remaining <= 0) endBreak(true);
        break;
    case State::Suppressed:
    case State::Paused:
    case State::OffHours:
        break;
    }
}
