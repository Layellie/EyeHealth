#pragma once
#include <QDateTime>

// Pure calendar rules, kept apart from timers and settings so they can be tested directly.
namespace DayPlan {

// True when `minuteOfDay` lies in [start, end). The range may cross midnight; start == end means all day.
bool contains(int start, int end, int minuteOfDay);

// `days` has one bit per weekday, Monday = bit 0. A range that crosses midnight belongs to the day it starts on.
bool isWorkTime(const QDateTime &now, int days, int start, int end);

}
