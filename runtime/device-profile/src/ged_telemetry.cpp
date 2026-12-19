#include <nx/device_profile/profile.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

namespace nx::device_profile {
namespace {

bool read_text(const char* path, char* output, size_t capacity) {
    if (!output || capacity < 2) return false;
    output[0] = '\0';
#if defined(__ANDROID__)
    std::ifstream file(path);
    if (!file) return false;
    std::string value;
    std::getline(file, value);
    if (value.empty()) return false;
    std::snprintf(output, capacity, "%s", value.c_str());
    return true;
#else
    (void)path;
    return false;
#endif
}

bool parse_frequency(const char* path, uint32_t& frequency_khz) {
    char line[96]{};
    if (!read_text(path, line, sizeof(line))) return false;
    unsigned long level = 0;
    unsigned long khz = 0;
    if (std::sscanf(line, "%lu %lu", &level, &khz) == 2 && khz > 0 &&
        khz <= 5000000ul) {
        frequency_khz = static_cast<uint32_t>(khz);
        return true;
    }
    // Some kernel builds expose only the frequency in the file.
    if (std::sscanf(line, "%lu", &khz) == 1 && khz > 0 && khz <= 5000000ul) {
        frequency_khz = static_cast<uint32_t>(khz);
        return true;
    }
    return false;
}

bool parse_gpu_utilization(const char* text, GedSnapshot& out) {
    unsigned int loading = 0, blocking = 0, idle = 0;
    char trailing = 0;
    if (!text || std::sscanf(text, "%u %u %u %c", &loading, &blocking, &idle, &trailing) != 3 ||
        loading > 100 || blocking > 100 || idle > 100)
        return false;

    out.gpu_loading_percent = loading;
    out.gpu_blocking_percent = blocking;
    out.gpu_idle_percent = idle;
    return true;
}

} // namespace

bool read_ged_snapshot(GedSnapshot& out) {
    out = {};
    if (!is_active()) return false;

#if defined(__ANDROID__)
    out.has_current_frequency =
        parse_frequency("/sys/kernel/ged/hal/current_freqency", out.current_frequency_khz);

    out.has_previous_frequency =
        parse_frequency("/sys/kernel/ged/hal/previous_freqency", out.previous_frequency_khz);

    out.has_raw_gpu_utilization =
        read_text("/sys/kernel/ged/hal/gpu_utilization",
                  out.raw_gpu_utilization, sizeof(out.raw_gpu_utilization));
    out.has_gpu_utilization_components =
        out.has_raw_gpu_utilization && parse_gpu_utilization(out.raw_gpu_utilization, out);

    // Do not fall back to MediaTek's Mali devfreq cur_freq node here. On this
    // platform its governor is "dummy", so the value may be stale between
    // thermal callbacks and is not a reliable live GED frequency substitute.
    return out.has_current_frequency || out.has_previous_frequency ||
           out.has_raw_gpu_utilization;
#else
    return false;
#endif
}
} // namespace nx::device_profile
