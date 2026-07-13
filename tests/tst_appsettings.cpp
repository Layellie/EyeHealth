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
};
QTEST_GUILESS_MAIN(TestAppSettings)
#include "tst_appsettings.moc"
