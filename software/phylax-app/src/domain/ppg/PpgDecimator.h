#pragma once

#include "domain/ppg/PpgSample.h"

#include <cstdint>
#include <vector>

class PpgDecimator
{
public:
    explicit PpgDecimator(int factor);

    void reset();

    void add(const PpgSample& sample, std::vector<PpgSample>& output);

    int factor() const { return m_factor; }
    int pendingCount() const { return m_count; }

private:
    int m_factor;
    uint64_t m_redSum = 0;
    uint64_t m_infraredSum = 0;
    int m_count = 0;
};
