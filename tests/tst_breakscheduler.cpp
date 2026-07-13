#include <QtTest>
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
        QCOMPARE(b->remainingSeconds(), 599); // reset then normal tick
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
