#include <algorithm>
#include <cmath>
#include "PPGMsptdBeatDetector.hpp"

namespace {

std::vector<double> detrend_linear(const std::vector<double>& x) {
    size_t n = x.size();
    if (n < 2) {
        return x;
    }

    double t_mean = (static_cast<double>(n) - 1.0) / 2.0;
    double x_mean = 0.0;
    for (double v : x) {
        x_mean += v;
    }
    x_mean /= static_cast<double>(n);

    double numerator = 0.0;
    double denominator = 0.0;
    for (size_t i = 0; i < n; i++) {
        double dt = static_cast<double>(i) - t_mean;
        numerator += dt * (x[i] - x_mean);
        denominator += dt * dt;
    }
    double slope = denominator != 0.0 ? numerator / denominator : 0.0;
    double intercept = x_mean - slope * t_mean;

    std::vector<double> result(n);
    for (size_t i = 0; i < n; i++) {
        result[i] = x[i] - (intercept + slope * static_cast<double>(i));
    }
    return result;
}

struct LocalExtrema {
    std::vector<size_t> peaks;
    std::vector<size_t> onsets;
};

LocalExtrema detect_peaks_and_onsets_using_msptd(const std::vector<double>& x_raw) {
    size_t n = x_raw.size();
    LocalExtrema result;

    if (n < 3) {
        return result;
    }
    size_t l = (n + 1) / 2 - 1;
    if (l < 1) {
        return result;
    }

    std::vector<double> x = detrend_linear(x_raw);

    std::vector<std::vector<bool>> m_max(l, std::vector<bool>(n, false));
    std::vector<std::vector<bool>> m_min(l, std::vector<bool>(n, false));

    for (size_t k = 1; k <= l; k++) {
        for (size_t j = k; j <= n - k - 1; j++) {
            if (x[j] > x[j - k] && x[j] > x[j + k]) {
                m_max[k - 1][j] = true;
            }
            if (x[j] < x[j - k] && x[j] < x[j + k]) {
                m_min[k - 1][j] = true;
            }
        }
    }

    size_t lambda_max_idx = 0;
    size_t lambda_min_idx = 0;
    size_t best_max_count = 0;
    size_t best_min_count = 0;
    for (size_t k = 0; k < l; k++) {
        size_t max_count = 0;
        size_t min_count = 0;
        for (size_t j = 0; j < n; j++) {
            if (m_max[k][j]) max_count++;
            if (m_min[k][j]) min_count++;
        }
        if (max_count > best_max_count) {
            best_max_count = max_count;
            lambda_max_idx = k;
        }
        if (min_count > best_min_count) {
            best_min_count = min_count;
            lambda_min_idx = k;
        }
    }

    for (size_t j = 0; j < n; j++) {
        bool is_peak = true;
        for (size_t k = 0; k <= lambda_max_idx; k++) {
            if (!m_max[k][j]) {
                is_peak = false;
                break;
            }
        }
        if (is_peak) {
            result.peaks.push_back(j);
        }

        bool is_onset = true;
        for (size_t k = 0; k <= lambda_min_idx; k++) {
            if (!m_min[k][j]) {
                is_onset = false;
                break;
            }
        }
        if (is_onset) {
            result.onsets.push_back(j);
        }
    }

    return result;
}
}

PPGMsptdResult msptd_beat_detector(const std::vector<double>& sig, int fs) {
    PPGMsptdResult final_result;
    size_t total = sig.size();
    if (total == 0) {
        return final_result;
    }

    constexpr double WIN_LEN_S = 6.0;
    constexpr double OVERLAP_FRACTION = 0.2;
    size_t no_samps_in_win = static_cast<size_t>(std::llround(WIN_LEN_S * static_cast<double>(fs)));

    std::vector<size_t> win_starts;
    std::vector<size_t> win_ends;

    if (total <= no_samps_in_win) {
        win_starts.push_back(0);
        win_ends.push_back(total - 1);
    } else {
        size_t win_offset = static_cast<size_t>(
            std::llround(static_cast<double>(no_samps_in_win) * (1.0 - OVERLAP_FRACTION)));
        if (win_offset == 0) {
            win_offset = 1;
        }

        size_t last_start_bound = total - no_samps_in_win - 1;
        for (size_t start = 0; start <= last_start_bound; start += win_offset) {
            win_starts.push_back(start);
            win_ends.push_back(start + no_samps_in_win);
        }

        if (win_ends.empty() || win_ends.back() < total - 1) {
            win_starts.push_back(total - no_samps_in_win - 1);
            win_ends.push_back(total - 1);
        }
    }

    size_t tol = static_cast<size_t>(std::ceil(static_cast<double>(fs) * 0.05));

    std::vector<size_t> all_peaks;
    std::vector<size_t> all_onsets;

    for (size_t w = 0; w < win_starts.size(); w++) {
        size_t start = win_starts[w];
        size_t end = win_ends[w];

        std::vector<double> win_sig(sig.begin() + static_cast<std::ptrdiff_t>(start),
                                     sig.begin() + static_cast<std::ptrdiff_t>(end) + 1);

        LocalExtrema local = detect_peaks_and_onsets_using_msptd(win_sig);

        for (size_t& p : local.peaks) {
            size_t lo = p >= tol ? p - tol : 0;
            size_t hi = std::min(p + tol, win_sig.size() - 1);
            size_t best = lo;
            for (size_t idx = lo + 1; idx <= hi; idx++) {
                if (win_sig[idx] > win_sig[best]) {
                    best = idx;
                }
            }
            p = best;
        }
        for (size_t& t : local.onsets) {
            size_t lo = t >= tol ? t - tol : 0;
            size_t hi = std::min(t + tol, win_sig.size() - 1);
            size_t best = lo;
            for (size_t idx = lo + 1; idx <= hi; idx++) {
                if (win_sig[idx] < win_sig[best]) {
                    best = idx;
                }
            }
            t = best;
        }

        for (size_t p : local.peaks) {
            all_peaks.push_back(p + start);
        }
        for (size_t t : local.onsets) {
            all_onsets.push_back(t + start);
        }
    }

    std::sort(all_peaks.begin(), all_peaks.end());
    all_peaks.erase(std::unique(all_peaks.begin(), all_peaks.end()), all_peaks.end());
    std::sort(all_onsets.begin(), all_onsets.end());
    all_onsets.erase(std::unique(all_onsets.begin(), all_onsets.end()), all_onsets.end());

    final_result.peaks = std::move(all_peaks);
    final_result.onsets = std::move(all_onsets);
    return final_result;
}
