#ifndef PPG_DEBUG_HPP
#define PPG_DEBUG_HPP

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>

std::ofstream open_ppg_debug_dump(const std::string& path);

void write_ppg_debug_sample(std::ofstream& file, size_t index,
                             uint32_t red_raw, double red_filtered,
                             uint32_t ir_raw, double ir_filtered);

std::ofstream open_ppg_window_dump(const std::string& path);

void write_ppg_window_record(std::ofstream& file, int window_index,
                              size_t start_sample, size_t end_sample, bool accepted);

struct PPGParameterRecord {
    double start_time_s;
    double end_time_s;

    std::string hr_status;
    std::optional<double> hr_value;
    std::optional<size_t> hr_peak_count;

    std::string spo2_status;
    std::optional<double> spo2_value;

    std::string rr_status;
    std::optional<double> rr_value;

    std::string rr_amplitude_status;
    std::optional<double> rr_amplitude_value;

    std::string rr_frequency_status;
    std::optional<double> rr_frequency_value;

    std::string rr_baseline_status;
    std::optional<double> rr_baseline_value;

    double pi_red_30s;
    double pi_ir_30s;
    double pi_ir_60s;
};

std::ofstream open_ppg_parameters_export(const std::string& path);

void write_ppg_parameters_record(std::ofstream& file, const PPGParameterRecord& record);

#endif
