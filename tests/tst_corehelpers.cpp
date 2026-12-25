#include <QtTest>
#include "core/DayPlan.h"
#include "core/IntervalCounter.h"
#include "core/ReleaseVersion.h"

class TestCoreHelpers : public QObject {
    Q_OBJECT
private slots:
    void rangeInsideOneDay() {
        QVERIFY(!DayPlan::contains(540, 1080, 539));
        QVERIFY(DayPlan::contains(540, 1080, 540));
        QVERIFY(DayPlan::contains(540, 1080, 1079));
        QVERIFY(!DayPlan::contains(540, 1080, 1080));
    }
    void rangeAcrossMidnightAndAllDay() {
        QVERIFY(DayPlan::contains(1140, 420, 1439));
        QVERIFY(DayPlan::contains(1140, 420, 0));
        QVERIFY(!DayPlan::contains(1140, 420, 420));
        QVERIFY(!DayPlan::contains(1140, 420, 1139));
        QVERIFY(DayPlan::contains(600, 600, 0));
    }
    void workTimeUsesWeekdays() {
        constexpr int weekdays = 0b0011111;
        const QDate friday(2026, 12, 25);
        QCOMPARE(friday.dayOfWeek(), 5);
        QVERIFY(DayPlan::isWorkTime(QDateTime(friday, QTime(9, 0)), weekdays, 540, 1080));
        QVERIFY(!DayPlan::isWorkTime(QDateTime(friday, QTime(18, 0)), weekdays, 540, 1080));
        QVERIFY(!DayPlan::isWorkTime(QDateTime(friday.addDays(1), QTime(12, 0)), weekdays, 540, 1080));
        QVERIFY(!DayPlan::isWorkTime(QDateTime(friday, QTime(12, 0)), 0, 540, 1080));
    }
    void nightShiftBelongsToItsStartDay() {
        constexpr int fridayOnly = 0b0010000;
        const QDate friday(2026, 12, 25);
        QVERIFY(DayPlan::isWorkTime(QDateTime(friday, QTime(23, 0)), fridayOnly, 1320, 360));
        QVERIFY(DayPlan::isWorkTime(QDateTime(friday.addDays(1), QTime(5, 59)), fridayOnly, 1320, 360));
        QVERIFY(!DayPlan::isWorkTime(QDateTime(friday, QTime(5, 0)), fridayOnly, 1320, 360));
        QVERIFY(!DayPlan::isWorkTime(QDateTime(friday.addDays(1), QTime(23, 0)), fridayOnly, 1320, 360));
    }
    void intervalCounterStaysDueUntilReset() {
        IntervalCounter c;
        c.advance(1000);
        QVERIFY(!c.due()); // off by default
        c.setInterval(60);
        c.advance(59);
        QVERIFY(!c.due());
        c.advance(500);
        QVERIFY(c.due());
        c.advance(1);
        QVERIFY(c.due());
        c.reset();
        c.advance(59);
        QVERIFY(!c.due());
        c.setInterval(30); // a new interval starts over
        QVERIFY(!c.due());
        c.setInterval(0);
        c.advance(100);
        QVERIFY(!c.due());
    }
    void versionComparison() {
        using ReleaseVersion::isNewer;
        QVERIFY(isNewer("v1.2.0", "1.1.0"));
        QVERIFY(isNewer("1.10.0", "1.9.9"));
        QVERIFY(!isNewer("v1.1.0", "1.1.0"));
        QVERIFY(!isNewer("v1.1", "1.1.0"));
        QVERIFY(!isNewer("v1.0.9", "1.1.0"));
        QVERIFY(!isNewer("", "1.1.0"));
        QVERIFY(!isNewer("latest", "1.1.0"));
        QVERIFY(!isNewer("v2.0.0-beta", "1.1.0"));
    }
};
QTEST_GUILESS_MAIN(TestCoreHelpers)
#include "tst_corehelpers.moc"
