#pragma once

#include "domain/alarm/AlarmIndicator.h"
#include "domain/news2/News2Score.h"

namespace AlarmPolicy
{

qint64 muteDurationMilliseconds(News2::ResponseLevel level);

bool shouldCancelMute(News2::ResponseLevel previousLevel, News2::ResponseLevel currentLevel);

struct Indication
{
    LedPattern led = LedPattern::SteadyGreen;
    BuzzerPattern buzzer = BuzzerPattern::Silent;

    bool operator==(const Indication& other) const
    {
        return led == other.led && buzzer == other.buzzer;
    }
};

Indication indication(
    News2::ResponseLevel level,
    bool isMuted,
    bool isTechnicalAlarmActive,
    bool isNightMode
);
}
