#include "DayPlan.h"

bool DayPlan::contains(int start, int end, int minuteOfDay) {
    if (start == end) return true;
    if (start < end) return minuteOfDay >= start && minuteOfDay < end;
    return minuteOfDay >= start || minuteOfDay < end;
}

bool DayPlan::isWorkTime(const QDateTime &now, int days, int start, int end) {
    const int minute = now.time().hour() * 60 + now.time().minute();
    if (!contains(start, end, minute)) return false;
    const bool startedYesterday = start > end && minute < end;
    const QDate day = startedYesterday ? now.date().addDays(-1) : now.date();
    return (days & (1 << (day.dayOfWeek() - 1))) != 0;
}
