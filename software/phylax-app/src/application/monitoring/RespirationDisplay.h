#pragma once

#include "domain/ppg/Biquad.h"

#include <cstdint>

class RespirationDisplay
{
public:
    RespirationDisplay();

    double value(double invertedBaseline);

private:
    Biquad m_highPass[2];
    Biquad m_lowPass[2];
    bool m_isPrimed = false;
    double m_envelope = 0.0;
    int64_t m_sampleCount = 0;
};
