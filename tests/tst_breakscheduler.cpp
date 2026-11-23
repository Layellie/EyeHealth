#include <QtTest>
#include <QTimer>
#include "core/BreakScheduler.h"

using S = BreakScheduler::State;
using FB = BreakScheduler::FullscreenBehavior;

static void ticks(BreakScheduler &b, int n) { for (int i = 0; i < n; ++i) b.tick(); }

class TestBreakScheduler : public QObject {
    Q_OBJECT
    qint64 m_now = 0;
    BreakScheduler *make(int workSec = 10, int breakSec = 5) {
        auto *b = new BreakScheduler(this);
        m_now = 1'000'000;
        b->setClock([this] { m_now += 1000; return m_now; });
        b->setWorkDuration(workSec);
        b->setBreakDuration(breakSec);
        b->start();
        return b;
    }
private slots:
    void startsWorking() {
        auto *b = make();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
    }
    void countsDown() {
        auto *b = make();
        ticks(*b, 3);
        QCOMPARE(b->remainingSeconds(), 7);
    }
    void breakStartsWhenWorkExpires() {
        auto *b = make();
        QSignalSpy started(b, &BreakScheduler::breakStarted);
        ticks(*b, 10);
        QCOMPARE(b->state(), S::OnBreak);
        QCOMPARE(b->remainingSeconds(), 5);
        QCOMPARE(started.count(), 1);
    }
    void breakEndsBackToWork() {
        auto *b = make();
        ticks(*b, 10);
        QSignalSpy ended(b, &BreakScheduler::breakEnded);
        ticks(*b, 5);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
        QCOMPARE(ended.count(), 1);
    }
    void fullscreenPostponesSilently() {
        auto *b = make();
        b->setBehavior(FB::Postpone);
        b->setFullscreenCheck([] { return true; });
        QSignalSpy chime(b, &BreakScheduler::chimeRequested);
        ticks(*b, 10);
        QCOMPARE(b->state(), S::Suppressed);
        QCOMPARE(chime.count(), 0);
    }
    void fullscreenSoundOnlyChimesOnce() {
        auto *b = make();
        b->setBehavior(FB::SoundOnly);
        b->setFullscreenCheck([] { return true; });
        QSignalSpy chime(b, &BreakScheduler::chimeRequested);
        ticks(*b, 12);
        QCOMPARE(b->state(), S::Suppressed);
        QCOMPARE(chime.count(), 1);
    }
    void fullscreenShowAnywayBreaks() {
        auto *b = make();
        b->setBehavior(FB::ShowAnyway);
        b->setFullscreenCheck([] { return true; });
        ticks(*b, 10);
        QCOMPARE(b->state(), S::OnBreak);
    }
    void suppressedReleasesWhenFullscreenEnds() {
        auto *b = make();
        bool fs = true;
        b->setFullscreenCheck([&fs] { return fs; });
        ticks(*b, 11);
        QCOMPARE(b->state(), S::Suppressed);
        fs = false;
        b->tick();
        QCOMPARE(b->state(), S::OnBreak);
    }
    void pauseFreezesAndResumeRestores() {
        auto *b = make();
        ticks(*b, 2);
        b->pause();
        ticks(*b, 5);
        QCOMPARE(b->state(), S::Paused);
        QCOMPARE(b->remainingSeconds(), 8);
        b->resume();
        QCOMPARE(b->state(), S::Working);
    }
    void postponeFromBreak() {
        auto *b = make();
        ticks(*b, 10);
        b->postpone(300);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 300);
    }
    void skipBreakRestartsFullWork() {
        auto *b = make();
        ticks(*b, 10);
        b->skipBreak();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
    }
    void beginBreakNowWorks() {
        auto *b = make();
        b->beginBreakNow();
        QCOMPARE(b->state(), S::OnBreak);
    }
    void sleepGapRestartsWorkTimer() {
        auto *b = make(600, 20);
        ticks(*b, 100);
        QCOMPARE(b->remainingSeconds(), 500);
        m_now += 10 * 60 * 1000; // 10 min sleep
        b->tick();
        QCOMPARE(b->remainingSeconds(), 600);
    }
    void sleepGapDuringBreakEndsBreak() {
        auto *b = make(10, 20);
        ticks(*b, 10);
        QCOMPARE(b->state(), S::OnBreak);
        QSignalSpy ended(b, &BreakScheduler::breakEnded);
        m_now += 10 * 60 * 1000;
        b->tick();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
        QCOMPARE(ended.count(), 1);
    }
    void sleepGapDuringSuppressedReturnsToWorking() {
        auto *b = make(10, 5);
        b->setFullscreenCheck([] { return true; });
        ticks(*b, 10);
        QCOMPARE(b->state(), S::Suppressed);
        m_now += 10 * 60 * 1000;
        b->tick();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
    }
    void sleepBoundary90sDoesNotReset() {
        auto *b = make(600, 20);
        qint64 t = 1'000'000;
        b->setClock([&] { return t; });
        b->start();
        t += 10'000;
        b->tick();
        QCOMPARE(b->remainingSeconds(), 590);
        t += 90'000; // exact boundary (not > 90s)
        b->tick();
        QCOMPARE(b->remainingSeconds(), 500);
        t += 90'001; // > 90s -> sleep reset
        b->tick();
        QCOMPARE(b->remainingSeconds(), 600);
    }
    void pauseStopsTimerAndResumeDoesNotTriggerSleepReset() {
        auto *b = make(600, 20);
        qint64 t = 1'000'000;
        b->setClock([&] { return t; });
        b->start();
        auto *timer = b->findChild<QTimer *>();
        QVERIFY(timer != nullptr);
        QVERIFY(timer->isActive());

        t += 50'000;
        b->tick();
        QCOMPARE(b->remainingSeconds(), 550);

        b->pause();
        QVERIFY(!timer->isActive());
        b->pause(); // double pause must not overwrite m_beforePause
        QCOMPARE(b->state(), S::Paused);

        // Long pause (> 90s) or sleep while paused
        t += 10 * 60 * 1000;
        b->tick();
        QCOMPARE(b->state(), S::Paused);
        QCOMPARE(b->remainingSeconds(), 550);

        b->resume();
        QVERIFY(timer->isActive());
        QCOMPARE(b->state(), S::Working);
        t += 1000;
        b->tick();
        QCOMPARE(b->remainingSeconds(), 549); // no false sleep reset
    }
    void elapsedTimeAccumulatesSubSecondAndDelayedTicks() {
        auto *b = make(100, 10);
        qint64 t = 1'000'000;
        b->setClock([&] { return t; });
        b->start();

        t += 2500; // 2.5s delayed tick
        b->tick();
        QCOMPARE(b->remainingSeconds(), 98);

        t += 600; // +0.6s -> 1.1s accumulated -> -1s, 100ms carried
        b->tick();
        QCOMPARE(b->remainingSeconds(), 97);

        t += 800; // +0.8s -> 0.9s accumulated -> no change yet
        b->tick();
        QCOMPARE(b->remainingSeconds(), 97);

        t += 100; // +0.1s -> 1.0s accumulated -> -1s
        b->tick();
        QCOMPARE(b->remainingSeconds(), 96);

        t -= 5000; // backward clock jump must not corrupt countdown
        b->tick();
        QCOMPARE(b->remainingSeconds(), 96);
    }
    void suppressedUsesSlowerPollAndEmitsBreakStartedOnRelease() {
        auto *b = make(10, 5);
        bool fs = true;
        b->setFullscreenCheck([&] { return fs; });
        auto *timer = b->findChild<QTimer *>();
        QVERIFY(timer != nullptr);
        QCOMPARE(timer->interval(), 1000);

        ticks(*b, 10);
        QCOMPARE(b->state(), S::Suppressed);
        QVERIFY(timer->interval() > 1000);

        QSignalSpy started(b, &BreakScheduler::breakStarted);
        fs = false;
        b->tick();
        QCOMPARE(b->state(), S::OnBreak);
        QCOMPARE(b->remainingSeconds(), 5);
        QCOMPARE(started.count(), 1);
        QCOMPARE(timer->interval(), 1000);
    }
    void postponeAndSkipEdgeCases() {
        auto *b = make(10, 5);
        QSignalSpy ended(b, &BreakScheduler::breakEnded);

        // No-op while Working
        b->postpone(300);
        QCOMPARE(b->remainingSeconds(), 10);
        b->skipBreak();
        QCOMPARE(b->remainingSeconds(), 10);
        QCOMPARE(ended.count(), 0);

        // From Suppressed: returns to Working, does NOT emit breakEnded
        b->setFullscreenCheck([] { return true; });
        ticks(*b, 10);
        QCOMPARE(b->state(), S::Suppressed);
        b->postpone(300);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 300);
        QCOMPARE(ended.count(), 0);

        // From OnBreak: emits breakEnded
        b->beginBreakNow();
        QCOMPARE(b->state(), S::OnBreak);
        b->postpone(300);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 300);
        QCOMPARE(ended.count(), 1);

        // skipBreak from OnBreak emits breakEnded
        b->beginBreakNow();
        b->skipBreak();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
        QCOMPARE(ended.count(), 2);

        // Paused: beginBreakNow / postpone / skipBreak are no-ops
        b->pause();
        b->beginBreakNow();
        b->postpone(60);
        b->skipBreak();
        QCOMPARE(b->state(), S::Paused);
    }
    void nonPositiveDurationsAreClamped() {
        auto *b = make(10, 5);
        b->setWorkDuration(0);
        QCOMPARE(b->workDuration(), 1);
        QCOMPARE(b->remainingSeconds(), 1);
        b->setBreakDuration(-10);
        QCOMPARE(b->breakDuration(), 1);
    }
    void afkIdleResetsWorkAndSuppressedTimers() {
        auto *b = make(600, 20);
        int idle = 0;
        b->setIdleSecondsCheck([&] { return idle; });
        b->setIdleThresholdSeconds(180);

        ticks(*b, 100);
        QCOMPARE(b->remainingSeconds(), 500);

        idle = 180; // user away for 3 min -> resets and holds at full workSec
        b->tick();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 600);
        b->tick();
        QCOMPARE(b->remainingSeconds(), 600);

        idle = 0; // user returns -> normal countdown resumes
        b->tick();
        QCOMPARE(b->remainingSeconds(), 599);

        // Suppressed state also resets back to Working when user goes AFK
        auto *b2 = make(5, 5);
        int idle2 = 0;
        b2->setFullscreenCheck([] { return true; });
        b2->setIdleSecondsCheck([&] { return idle2; });
        b2->setIdleThresholdSeconds(180);
        ticks(*b2, 5);
        QCOMPARE(b2->state(), S::Suppressed);
        idle2 = 200;
        b2->tick();
        QCOMPARE(b2->state(), S::Working);
        QCOMPARE(b2->remainingSeconds(), 5);
    }
    void sessionLockAndUnlockBehavior() {
        auto *b = make(600, 20);
        qint64 t = 1'000'000;
        b->setClock([&] { return t; });
        b->start();
        auto *timer = b->findChild<QTimer *>();
        QVERIFY(timer->isActive());

        t += 50'000;
        b->tick();
        t += 50'000;
        b->tick();
        QCOMPARE(b->remainingSeconds(), 500);

        // Short lock (< breakSec): resumes remaining without reset
        b->onSessionLocked();
        QVERIFY(!timer->isActive());
        t += 10'000;
        b->onSessionUnlocked();
        QVERIFY(timer->isActive());
        QCOMPARE(b->remainingSeconds(), 500);

        // Long lock (>= breakSec): resets work timer
        b->onSessionLocked();
        t += 30'000;
        b->onSessionUnlocked();
        QCOMPARE(b->remainingSeconds(), 600);

        // Lock during OnBreak ends break
        b->beginBreakNow();
        QSignalSpy ended(b, &BreakScheduler::breakEnded);
        b->onSessionLocked();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(ended.count(), 1);
        t += 5'000;
        b->onSessionUnlocked();
        QCOMPARE(b->state(), S::Working);
    }
    void systemResumeResetsActiveButPreservesPaused() {
        auto *b = make(600, 20);
        ticks(*b, 100);
        QCOMPARE(b->remainingSeconds(), 500);
        b->onSystemResumed();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 600);

        ticks(*b, 50);
        b->pause();
        b->onSystemResumed();
        QCOMPARE(b->state(), S::Paused);
        QCOMPARE(b->remainingSeconds(), 550);
    }
    void preBreakWarningTriggersPostponesAndSkipsFullscreen() {
        auto *b = make(30, 5);
        b->setPreBreakWarningSeconds(15);
        QSignalSpy warnSpy(b, &BreakScheduler::preBreakWarningChanged);

        ticks(*b, 14); // remaining = 16
        QCOMPARE(b->preBreakWarningActive(), false);
        QCOMPARE(warnSpy.count(), 0);

        b->tick(); // remaining = 15 -> warning turns on
        QCOMPARE(b->preBreakWarningActive(), true);
        QCOMPARE(warnSpy.count(), 1);

        // Postponing during pre-break warning works and clears warning
        b->postpone(300);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 300);
        QCOMPARE(b->preBreakWarningActive(), false);
        QCOMPARE(warnSpy.count(), 2);

        // Fullscreen active (Postpone behavior) suppresses pre-break warning
        auto *b2 = make(20, 5);
        b2->setPreBreakWarningSeconds(15);
        b2->setFullscreenCheck([] { return true; });
        ticks(*b2, 10); // remaining = 10
        QCOMPARE(b2->preBreakWarningActive(), false);
    }
    void breakCompletedOnlyEmitsOnNaturalCompletion() {
        auto *b = make(10, 5);
        QSignalSpy completed(b, &BreakScheduler::breakCompleted);

        // Skipped break must not count as completed
        b->beginBreakNow();
        b->skipBreak();
        QCOMPARE(completed.count(), 0);

        // Postponed break must not count as completed
        b->beginBreakNow();
        b->postpone(60);
        QCOMPARE(completed.count(), 0);

        // Natural break completion counts
        b->beginBreakNow();
        ticks(*b, 5);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(completed.count(), 1);
    }
    void changingWorkDurationRestartsCountdown() {
        auto *b = make();
        ticks(*b, 4);
        b->setWorkDuration(120);
        QCOMPARE(b->remainingSeconds(), 120);
    }
};
QTEST_GUILESS_MAIN(TestBreakScheduler)
#include "tst_breakscheduler.moc"
