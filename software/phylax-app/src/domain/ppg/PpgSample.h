#pragma once

#include <cstdint>

struct PpgSample
{
    uint32_t red = 0;
    uint32_t infrared = 0;
};

namespace Ppg
{

constexpr double SampleRateHz = 25.0;
constexpr double RespirationSampleRateHz = 5.0;
}
