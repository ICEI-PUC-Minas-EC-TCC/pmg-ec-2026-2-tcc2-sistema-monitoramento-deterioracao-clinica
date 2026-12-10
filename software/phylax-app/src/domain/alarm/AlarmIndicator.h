#pragma once

#include <QString>

enum class LedPattern
{
    Off,
    SteadyGreen,
    SteadyWhite,
    SteadyOrange,
    BlinkingOrange,
    SteadyRed,
    BlinkingRed
};

enum class BuzzerPattern
{
    Silent,
    LowPriority,
    MediumPriority,
    HighPriority
};

class AlarmIndicator
{
public:
    virtual ~AlarmIndicator() = default;

    virtual void apply(LedPattern led, BuzzerPattern buzzer) = 0;
};
