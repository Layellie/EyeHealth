#include <QtTest>
#include <QTemporaryDir>
#include "core/AppSettings.h"

class TestAppSettings : public QObject {
    Q_OBJECT
private slots:
    void defaults() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("t.ini"));
        QCOMPARE(s.workMinutes(), 20);
        QCOMPARE(s.breakSeconds(), 20);
        QCOMPARE(s.language(), QString());
        QCOMPARE(s.fullscreenBehavior(), 0);
        QCOMPARE(s.chimeEnabled(), true);
        QCOMPARE(s.firstRunDone(), false);
        QCOMPARE(s.startWithWindows(), false);
        QCOMPARE(s.startMinimized(), false);
    }
    void roundTrip() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("t.ini");
        {
            AppSettings s(ini);
            s.setWorkMinutes(45);
            s.setBreakSeconds(60);
            s.setLanguage("tr");
            s.setFullscreenBehavior(1);
            s.setChimeEnabled(false);
            s.setFirstRunDone(true);
            s.setStartWithWindows(true);
            s.setStartMinimized(true);
        }
        AppSettings s2(ini);
        QCOMPARE(s2.workMinutes(), 45);
        QCOMPARE(s2.breakSeconds(), 60);
        QCOMPARE(s2.language(), QStringLiteral("tr"));
        QCOMPARE(s2.fullscreenBehavior(), 1);
        QCOMPARE(s2.chimeEnabled(), false);
        QCOMPARE(s2.firstRunDone(), true);
        QCOMPARE(s2.startWithWindows(), true);
        QCOMPARE(s2.startMinimized(), true);
    }
    void notifies() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("t.ini"));
        QSignalSpy spy(&s, &AppSettings::workMinutesChanged);
        s.setWorkMinutes(30);
        QCOMPARE(spy.count(), 1);
        s.setWorkMinutes(30); // same value -> no signal
        QCOMPARE(spy.count(), 1);
    }
    void clampsInvalidPersistedValues() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("corrupt.ini");
        {
            QSettings raw(ini, QSettings::IniFormat);
            raw.setValue("workMinutes", 0);
            raw.setValue("breakSeconds", -10);
            raw.setValue("fullscreenBehavior", 99);
            raw.sync();
        }
        AppSettings s(ini);
        QCOMPARE(s.workMinutes(), 1);
        QCOMPARE(s.breakSeconds(), 1);
        QCOMPARE(s.fullscreenBehavior(), 2);
    }
    void clampsSetterValues() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("bounds.ini"));
        s.setWorkMinutes(0);
        QCOMPARE(s.workMinutes(), 1);
        s.setWorkMinutes(999);
        QCOMPARE(s.workMinutes(), 240);
        s.setBreakSeconds(-5);
        QCOMPARE(s.breakSeconds(), 1);
        s.setBreakSeconds(9999);
        QCOMPARE(s.breakSeconds(), 1800);
        s.setFullscreenBehavior(-2);
        QCOMPARE(s.fullscreenBehavior(), 0);
        s.setFullscreenBehavior(42);
        QCOMPARE(s.fullscreenBehavior(), 2);
    }
    void detectsExplicitStartWithWindowsKey() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("autostart.ini"));
        QCOMPARE(s.hasStartWithWindowsSetting(), false);
        s.setStartWithWindows(true);
        QCOMPARE(s.hasStartWithWindowsSetting(), true);
    }
    void idleResetDefaultsAndBounds() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("idle.ini"));
        QCOMPARE(s.idleResetEnabled(), true);
        QCOMPARE(s.idleThresholdMinutes(), 3);
        s.setIdleThresholdMinutes(0);
        QCOMPARE(s.idleThresholdMinutes(), 1);
        s.setIdleThresholdMinutes(999);
        QCOMPARE(s.idleThresholdMinutes(), 60);
        s.setIdleResetEnabled(false);
        QCOMPARE(s.idleResetEnabled(), false);
    }
    void excludedAppsRoundTrip() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("excl.ini");
        {
            AppSettings s(ini);
            QCOMPARE(s.excludedApps(), QString());
            s.setExcludedApps("  zoom.exe, obs64.exe  ");
        }
        AppSettings s2(ini);
        QCOMPARE(s2.excludedApps(), QStringLiteral("zoom.exe, obs64.exe"));
    }
    void dailyStatsResetAcrossDates() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("stats.ini"));
        const QDate day1(2026, 11, 23);
        const QDate day2(2026, 11, 24);
        QCOMPARE(s.completedBreaksForDate(day1), 0);
        s.recordCompletedBreak(day1);
        s.recordCompletedBreak(day1);
        QCOMPARE(s.completedBreaksForDate(day1), 2);
        QCOMPARE(s.completedBreaksForDate(day2), 0);
        s.recordCompletedBreak(day2);
        QCOMPARE(s.completedBreaksForDate(day2), 1);
        QCOMPARE(s.completedBreaksForDate(day1), 2); // earlier days are kept
    }
    void weekHistoryAndStreak() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("week.ini"));
        const QDate today(2026, 3, 2); // week spans a month boundary
        QCOMPARE(s.streakForDate(today), 0);
        QCOMPARE(s.completedBreaksForWeek(today), QList<int>({0, 0, 0, 0, 0, 0, 0}));

        s.recordCompletedBreak(today.addDays(-4)); // separated by a gap on -3
        s.recordCompletedBreak(today.addDays(-2));
        s.recordCompletedBreak(today.addDays(-1));
        s.recordCompletedBreak(today.addDays(-1));
        QCOMPARE(s.completedBreaksForWeek(today), QList<int>({0, 0, 1, 0, 1, 2, 0}));
        QCOMPARE(s.streakForDate(today), 2); // no break yet today: streak still stands
        s.recordCompletedBreak(today);
        QCOMPARE(s.streakForDate(today), 3);
        QCOMPARE(s.streakForDate(today.addDays(2)), 0); // a full day was missed
    }
    void oldHistoryIsPruned() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("prune.ini"));
        const QDate today(2026, 12, 25);
        s.recordCompletedBreak(today.addDays(-401));
        s.recordCompletedBreak(today.addDays(-400));
        s.recordCompletedBreak(today);
        QCOMPARE(s.completedBreaksForDate(today.addDays(-401)), 0);
        QCOMPARE(s.completedBreaksForDate(today.addDays(-400)), 1);
        QCOMPARE(s.completedBreaksForDate(today), 1);
    }
    void migratesSingleDayStats() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("legacy.ini");
        {
            QSettings raw(ini, QSettings::IniFormat);
            raw.setValue("statsDate", "2026-11-23");
            raw.setValue("completedBreaksToday", 7);
        }
        { AppSettings s(ini); QCOMPARE(s.completedBreaksForDate(QDate(2026, 11, 23)), 7); }
        QSettings raw(ini, QSettings::IniFormat);
        QVERIFY(!raw.contains("statsDate"));
        QVERIFY(!raw.contains("completedBreaksToday"));
    }
    void profilesKeepTheirOwnDurations() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("profiles.ini");
        {
            AppSettings s(ini);
            QCOMPARE(s.profile(), QStringLiteral("general"));
            s.setWorkMinutes(33);
            QSignalSpy work(&s, &AppSettings::workMinutesChanged);
            QSignalSpy rest(&s, &AppSettings::breakSecondsChanged);
            s.setProfile("game");
            QCOMPARE(work.count(), 1);
            QCOMPARE(rest.count(), 1);
            QCOMPARE(s.workMinutes(), 45);
            QCOMPARE(s.breakSeconds(), 60);
            s.setWorkMinutes(50);
        }
        AppSettings s(ini);
        QCOMPARE(s.profile(), QStringLiteral("game"));
        QCOMPARE(s.workMinutes(), 50);
        s.setProfile("code");
        QCOMPARE(s.workMinutes(), 25);
        s.setProfile("no such profile");
        QCOMPARE(s.profile(), QStringLiteral("general"));
        QCOMPARE(s.workMinutes(), 33);
    }
    void accentColorIsValidated() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("accent.ini"));
        QSignalSpy spy(&s, &AppSettings::accentColorChanged);
        s.setAccentColor("#12AbeF");
        QCOMPARE(s.accentColor(), QStringLiteral("#12AbeF"));
        s.setAccentColor("red; }");
        QCOMPARE(s.accentColor(), QString());
        s.setAccentColor("#123");
        QCOMPARE(s.accentColor(), QString());
        QCOMPARE(spy.count(), 2);
    }
    void scheduleSettingsAreClamped() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("schedule.ini"));
        QCOMPARE(s.workHoursEnabled(), false);
        QCOMPARE(s.workDays(), 0b0011111);
        s.setWorkDays(999);
        QCOMPARE(s.workDays(), 127);
        s.setWorkDayEnd(5000);
        QCOMPARE(s.workDayEnd(), 1439);
        s.setAutoTheme(7);
        QCOMPARE(s.autoTheme(), int(AppSettings::FollowClock));
        s.setBlinkMinutes(0);
        QCOMPARE(s.blinkMinutes(), 1);
        QCOMPARE(s.updateCheck(), false); // no network access unless asked for
    }
    void appearanceAndLongBreakRoundTrip() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("v12.ini");
        const QDateTime until(QDate(2026, 12, 26), QTime(6, 0));
        {
            AppSettings s(ini);
            QCOMPARE(s.theme(), QStringLiteral("graphite"));
            QCOMPARE(s.miniMode(), false);
            QCOMPARE(s.hotkeysEnabled(), true);
            QCOMPARE(s.longBreakEnabled(), false);
            QCOMPARE(s.longBreakEvery(), 3);
            QCOMPARE(s.longBreakMinutes(), 5);
            QVERIFY(!s.pausedUntil().isValid());
            s.setTheme("oledBlack");
            s.setMiniMode(true);
            s.setHotkeysEnabled(false);
            s.setLongBreakEnabled(true);
            s.setLongBreakEvery(99);
            s.setLongBreakMinutes(0);
            s.setMiniPosition(QPoint(-1200, 40));
            s.setPausedUntil(until);
        }
        AppSettings s2(ini);
        QCOMPARE(s2.theme(), QStringLiteral("oledBlack"));
        QCOMPARE(s2.miniMode(), true);
        QCOMPARE(s2.hotkeysEnabled(), false);
        QCOMPARE(s2.longBreakEnabled(), true);
        QCOMPARE(s2.longBreakEvery(), 12);
        QCOMPARE(s2.longBreakMinutes(), 1);
        QCOMPARE(s2.miniPosition(), QPoint(-1200, 40));
        QCOMPARE(s2.pausedUntil(), until);
        s2.setPausedUntil({});
        QVERIFY(!s2.pausedUntil().isValid());
    }
};
QTEST_GUILESS_MAIN(TestAppSettings)
#include "tst_appsettings.moc"
