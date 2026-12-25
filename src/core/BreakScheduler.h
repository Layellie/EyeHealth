#pragma once
#include <QDateTime>
#include <QObject>
#include <QElapsedTimer>
#include <functional>

class QTimer;

class BreakScheduler : public QObject {
    Q_OBJECT
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
public:
    enum class State { Working = 0, OnBreak = 1, Suppressed = 2, Paused = 3, OffHours = 4 };
    Q_ENUM(State)
    enum class FullscreenBehavior { Postpone = 0, SoundOnly = 1, ShowAnyway = 2 };

    explicit BreakScheduler(QObject *parent = nullptr);

    // Seconds until the next 06:00. Between midnight and 04:00 that is the same morning.
    static int secondsUntilMorning(const QDateTime &now);

    void setWorkDuration(int seconds);
    void setBreakDuration(int seconds);
    void setBehavior(FullscreenBehavior b);
    void setFullscreenCheck(std::function<bool()> fn);
    // While this returns true breaks always wait silently, whatever the fullscreen behavior is.
    void setBusyCheck(std::function<bool()> fn);
    // Outside working hours nothing counts down. A break or pause in progress is not cut short.
    void setOffHours(bool offHours);
    void setIdleSecondsCheck(std::function<int()> fn);
    void setIdleThresholdSeconds(int seconds);
    void setPreBreakWarningSeconds(int seconds);
    // After `everyCompleted` completed short breaks the next one lasts `seconds`. 0 disables the cycle.
    void setLongBreak(int everyCompleted, int seconds);
    void setClock(std::function<qint64()> nowMs);

    int remainingSeconds() const { return m_remaining; }
    State state() const { return m_state; }
    int workDuration() const { return m_workSec; }
    int breakDuration() const { return m_breakSec; }
    int phaseTotalSeconds() const { return m_phaseTotalSec; }
    bool waitingForBusy() const { return m_state == State::Suppressed && m_heldByBusy; }
    // True when a break or reminder would interrupt a fullscreen app or a call.
    bool holdBreak() const { return busy() || (fullscreenActive() && m_behavior != FullscreenBehavior::ShowAnyway); }
    bool preBreakWarningActive() const { return m_preBreakActive; }
    bool longBreakActive() const { return m_state == State::OnBreak && m_longBreak; }
    // Short breaks left before the long one, or -1 when the cycle is off.
    int shortBreaksUntilLong() const;
    bool timedPauseActive() const { return m_state == State::Paused && m_pauseDeadlineMs >= 0; }

public slots:
    void start();
    void pause();
    void pauseFor(int seconds);
    void resume();
    void skipBreak();
    void postpone(int seconds);
    void beginBreakNow();
    void onSessionLocked();
    void onSessionUnlocked();
    void onSystemResumed();
    void tick();

signals:
    void remainingChanged();
    void stateChanged();
    void breakStarted();
    void breakEnded();
    void breakCompleted();
    void longBreakProgressChanged();
    void workSecondsElapsed(int seconds);
    void chimeRequested();
    void preBreakWarningChanged();

private:
    void setState(State s);
    void setRemaining(int r);
    void setPreBreakActive(bool active);
    void beginBreak();
    void endBreak(bool completed = false);
    void enterSuppressed();
    void resetClockAnchor();
    void startWorkPeriod();
    void restartTimer(int intervalMs);
    void runTimer();
    void setCompletedShortBreaks(int count);
    bool isLongBreakDue() const;
    void armPauseTimer();
    void finishTimedPauseIfDue();
    bool fullscreenActive() const;
    bool busy() const;
    qint64 now() const;

    QTimer *m_timer;
    QElapsedTimer m_monoClock;
    State m_state = State::Working;
    State m_beforePause = State::Working;
    int m_workSec = 20 * 60;
    int m_breakSec = 20;
    int m_workedSec = 0; // in the current work period
    int m_phaseTotalSec = 20 * 60;
    int m_remaining = 20 * 60;
    qint64 m_lastTickMs = 0;
    qint64 m_accumMs = 0;
    qint64 m_lockStartMs = 0;
    int m_idleThresholdSec = 0;
    int m_preBreakWarnSec = 0;
    int m_longBreakEvery = 0;
    int m_longBreakSec = 5 * 60;
    int m_completedShortBreaks = 0;
    qint64 m_pauseDeadlineMs = -1;
    bool m_longBreak = false;
    bool m_offHours = false;
    bool m_heldByBusy = false;
    bool m_hasLastTick = false;
    bool m_sessionLocked = false;
    bool m_preBreakActive = false;
    std::function<bool()> m_isFullscreen;
    std::function<bool()> m_isBusy;
    std::function<int()> m_idleSeconds;
    std::function<qint64()> m_nowMs;
    FullscreenBehavior m_behavior = FullscreenBehavior::Postpone;
};
