#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <functional>

class QTimer;

class BreakScheduler : public QObject {
    Q_OBJECT
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
public:
    enum class State { Working = 0, OnBreak = 1, Suppressed = 2, Paused = 3 };
    Q_ENUM(State)
    enum class FullscreenBehavior { Postpone = 0, SoundOnly = 1, ShowAnyway = 2 };

    explicit BreakScheduler(QObject *parent = nullptr);

    void setWorkDuration(int seconds);
    void setBreakDuration(int seconds);
    void setBehavior(FullscreenBehavior b);
    void setFullscreenCheck(std::function<bool()> fn);
    void setIdleSecondsCheck(std::function<int()> fn);
    void setIdleThresholdSeconds(int seconds);
    void setPreBreakWarningSeconds(int seconds);
    void setClock(std::function<qint64()> nowMs);

    int remainingSeconds() const { return m_remaining; }
    State state() const { return m_state; }
    int workDuration() const { return m_workSec; }
    int breakDuration() const { return m_breakSec; }
    int phaseTotalSeconds() const { return m_phaseTotalSec; }
    bool preBreakWarningActive() const { return m_preBreakActive; }

public slots:
    void start();
    void pause();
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
    bool fullscreenActive() const;
    qint64 now() const;

    QTimer *m_timer;
    QElapsedTimer m_monoClock;
    State m_state = State::Working;
    State m_beforePause = State::Working;
    int m_workSec = 20 * 60;
    int m_breakSec = 20;
    int m_phaseTotalSec = 20 * 60;
    int m_remaining = 20 * 60;
    qint64 m_lastTickMs = 0;
    qint64 m_accumMs = 0;
    qint64 m_lockStartMs = 0;
    int m_idleThresholdSec = 0;
    int m_preBreakWarnSec = 0;
    bool m_hasLastTick = false;
    bool m_sessionLocked = false;
    bool m_preBreakActive = false;
    std::function<bool()> m_isFullscreen;
    std::function<int()> m_idleSeconds;
    std::function<qint64()> m_nowMs;
    FullscreenBehavior m_behavior = FullscreenBehavior::Postpone;
};
