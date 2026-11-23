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
    }
};
QTEST_GUILESS_MAIN(TestAppSettings)
#include "tst_appsettings.moc"
