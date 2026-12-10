#pragma once

#include <QString>

namespace TimeFormat
{

constexpr qint64 Minute = 60'000;
constexpr qint64 Hour = 60 * Minute;

QString hoursMinutes(qint64 epochMilliseconds);
QString hoursMinutesSeconds(qint64 epochMilliseconds);
QString dayMonthHoursMinutes(qint64 epochMilliseconds);

QString duration(qint64 milliseconds);

QString minutesSeconds(qint64 milliseconds);

QString decimal(double value);
}
