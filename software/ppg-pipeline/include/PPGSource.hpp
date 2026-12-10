#ifndef PPG_SOURCE_HPP
#define PPG_SOURCE_HPP

#include <optional>
#include "PPG.hpp"

struct PPGSourceInfo {
    int sample_rate_hz;
    bool has_red_channel;
    bool raw_intensity = true;
};

PPGSourceInfo open_ppg_source();

std::optional<PPGSample> read_ppg_sample();

#endif
