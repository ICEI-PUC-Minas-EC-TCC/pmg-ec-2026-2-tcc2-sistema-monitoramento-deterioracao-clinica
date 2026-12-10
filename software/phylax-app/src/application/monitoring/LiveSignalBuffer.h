#pragma once

#include <cstdint>
#include <mutex>
#include <vector>

class LiveSignalBuffer
{
public:
    enum class Channel
    {
        Plethysmography,
        Respiration
    };

    static LiveSignalBuffer& forChannel(Channel channel);

    explicit LiveSignalBuffer(int capacity);

    void configure(double sampleRateHz);
    void append(double normalizedValue);

    bool hasData() const;
    double sampleRateHz() const;
    int64_t writtenCount() const;
    double valueAt(double absoluteIndex) const;

private:
    mutable std::mutex m_mutex;
    std::vector<double> m_samples;
    int64_t m_writtenCount = 0;
    double m_sampleRateHz = 25.0;
};
