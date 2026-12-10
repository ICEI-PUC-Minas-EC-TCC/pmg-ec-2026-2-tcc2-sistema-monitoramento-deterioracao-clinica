#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <vector>

namespace PredictionHours
{

constexpr qint64 HourMilliseconds = 3'600'000;

std::vector<HourlyVitals> endingWith(
    const std::vector<VitalsBlock>& blocks,
    qint64 latestBlockStart
);
}
