#include "domain/prediction/PredictionHours.h"

#include <algorithm>

namespace
{

HourlyVitals lastValuesUntil(const std::vector<VitalsBlock>& blocks, qint64 blockStart)
{
    HourlyVitals hour;
    hour.hourStart = blockStart;
    for(const VitalsBlock& block : blocks)
    {
        if(block.start > blockStart)
        {
            break;
        }
        for(ModelVital vital : AllModelVitals)
        {
            if(block[vital])
            {
                hour[vital] = block[vital];
            }
        }
    }
    return hour;
}

}

std::vector<HourlyVitals> PredictionHours::endingWith(
    const std::vector<VitalsBlock>& blocks,
    qint64 latestBlockStart
)
{
    if(blocks.empty() || blocks.front().start >= latestBlockStart)
    {
        return {};
    }
    const qint64 previousBlockStart =
        std::max(latestBlockStart - HourMilliseconds, blocks.front().start);
    return {
        lastValuesUntil(blocks, previousBlockStart),
        lastValuesUntil(blocks, latestBlockStart)
    };
}
