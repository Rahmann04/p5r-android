#include <nx/device_profile/profile.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <string>

#if defined(__ANDROID__) && defined(__aarch64__)
#include <sys/auxv.h>
#include <asm/hwcap.h>
#endif

#if defined(__ANDROID__)
#include <sched.h>
#include <unistd.h>
#endif

namespace nx::device_profile {
namespace {

bool read_uint(const std::string& path, uint64_t& value) {
    std::ifstream file(path);
    if (!file) return false;
    file >> value;
    return !file.fail() && value > 0;
}

bool parse_cpu_id(const std::string& text, size_t& position, uint32_t& cpu) {
    if (position >= text.size() || text[position] < '0' || text[position] > '9')
        return false;
    errno = 0;
    char* end = nullptr;
    const unsigned long value = std::strtoul(text.c_str() + position, &end, 10);
    if (errno == ERANGE || end == text.c_str() + position || value >= kMaxCpuIds)
        return false;
    position = static_cast<size_t>(end - text.c_str());
    cpu = static_cast<uint32_t>(value);
    return true;
}

bool parse_online_list(const std::string& text, uint64_t& mask) {
    mask = 0;
    size_t position = 0;
    while (position < text.size()) {
        uint32_t first = 0, last = 0;
        if (!parse_cpu_id(text, position, first)) return false;
        last = first;
        if (position < text.size() && text[position] == '-') {
            ++position;
            if (!parse_cpu_id(text, position, last) || last < first) return false;
        }
        for (uint32_t cpu = first; cpu <= last; ++cpu)
            mask |= uint64_t{1} << cpu;
        if (position == text.size()) break;
        if (text[position] != ',') return false;
        ++position;
        if (position == text.size()) return false;
    }
    return mask != 0;
}

bool read_effective_cpuset(uint64_t& mask) {
    mask = 0;
#if defined(__ANDROID__)
    auto try_file = [&mask](const std::string& path) {
        std::ifstream file(path);
        if (!file) return false;
        std::string value;
        std::getline(file, value);
        while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r'))
            value.pop_back();
        return !value.empty() && parse_online_list(value, mask);
    };

    // Android may use cgroup v1 (/dev/cpuset) or unified cgroup v2
    // (/sys/fs/cgroup). Read the cgroup's effective mask rather than the
    // process leader's sched affinity: NativeActivity may pin that leader
    // to LITTLE CPUs while the runtime still needs access to BIG CPUs.
    std::ifstream cgroup("/proc/self/cgroup");
    std::string line;
    while (std::getline(cgroup, line)) {
        const size_t first = line.find(':');
        const size_t second = first == std::string::npos ? first : line.find(':', first + 1);
        if (first == std::string::npos || second == std::string::npos) continue;
        const std::string controllers = line.substr(first + 1, second - first - 1);
        const std::string group = line.substr(second + 1);
        const bool unified = controllers.empty();
        if (!unified && controllers.find("cpuset") == std::string::npos) continue;

        const std::string root = unified ? "/sys/fs/cgroup" : "/dev/cpuset";
        if (try_file(root + group + "/cpuset.cpus.effective") ||
            try_file(root + group + "/cpuset.cpus") ||
            try_file(root + group + "/cpus"))
            return true;
        if (!unified) {
            const std::string alternate = "/sys/fs/cgroup/cpuset";
            if (try_file(alternate + group + "/cpuset.cpus.effective") ||
                try_file(alternate + group + "/cpuset.cpus") ||
                try_file(alternate + group + "/cpus"))
                return true;
        }
    }

    // Common Android mount-root fallbacks, for kernels that omit a cpuset
    // controller entry from /proc/self/cgroup.
    if (try_file("/sys/fs/cgroup/cpuset.cpus.effective") ||
        try_file("/dev/cpuset/cpus") ||
        try_file("/dev/cpuset/cpuset.cpus"))
        return true;
#endif
    return false;
}

} // namespace

bool query_cpu_features(CpuFeatures& out) {
    out = {};
    if (!is_active()) return false;
#if defined(__ANDROID__) && defined(__aarch64__)
    const unsigned long hwcap = getauxval(AT_HWCAP);
#ifdef AT_HWCAP2
    const unsigned long hwcap2 = getauxval(AT_HWCAP2);
#else
    const unsigned long hwcap2 = 0;
#endif
#ifdef HWCAP_ASIMD
    out.neon = (hwcap & HWCAP_ASIMD) != 0;
#else
    out.neon = true; // Advanced SIMD is mandatory in AArch64.
#endif
#ifdef HWCAP_AES
    out.aes = (hwcap & HWCAP_AES) != 0;
#endif
#ifdef HWCAP_SHA2
    out.sha2 = (hwcap & HWCAP_SHA2) != 0;
#endif
#ifdef HWCAP_ASIMDDP
    out.dot_product = (hwcap & HWCAP_ASIMDDP) != 0;
#endif
#ifdef HWCAP2_I8MM
    out.i8mm = (hwcap2 & HWCAP2_I8MM) != 0;
#endif
    return true;
#else
    return false;
#endif
}

bool query_cpu_topology(CpuTopology& out) {
    out = {};
    if (!is_active()) return false;

    // Physical CPU classification (online IDs and cluster capacities) is cached for
    // this process. The live online and effective-cpuset masks below are refreshed
    // periodically to follow hotplug and Android scheduling changes.
    static const CpuTopology snapshot = [] {
        CpuTopology result{};
#if defined(__ANDROID__)
        const long configured = sysconf(_SC_NPROCESSORS_CONF);
        const long online = sysconf(_SC_NPROCESSORS_ONLN);
        if (configured <= 0 || online <= 0) return result;

        const uint32_t count = static_cast<uint32_t>(
            std::min<long>(configured, static_cast<long>(kMaxCpuIds)));
        std::ifstream online_file("/sys/devices/system/cpu/online");
        std::string online_list;
        if (online_file) std::getline(online_file, online_list);

        if (!online_list.empty()) {
            if (!parse_online_list(online_list, result.online_mask)) return CpuTopology{};
        } else {
            // Conservative fallback for kernels without the online-list node.
            for (uint32_t cpu = 0; cpu < count &&
                 cpu < static_cast<uint32_t>(online); ++cpu)
                result.online_mask |= uint64_t{1} << cpu;
        }

        // Ignore IDs outside the configured CPU range rather than indexing
        // arrays with them; a mismatch makes the snapshot invalid.
        const uint64_t configured_mask = count == 64
            ? UINT64_MAX : ((uint64_t{1} << count) - 1);
        if (!result.online_mask || (result.online_mask & ~configured_mask))
            return CpuTopology{};

        for (uint32_t cpu = 0; cpu < count; ++cpu)
            if (result.online_mask & (uint64_t{1} << cpu))
                ++result.topology_cpu_count;
        result.online_cpu_count = result.topology_cpu_count;
        if (!result.topology_cpu_count) return CpuTopology{};

        uint64_t values[kMaxCpuIds]{};
        bool all_have_frequency = true;
        for (uint32_t cpu = 0; cpu < count; ++cpu) {
            if (!(result.online_mask & (uint64_t{1} << cpu))) continue;
            const std::string path = "/sys/devices/system/cpu/cpu" +
                std::to_string(cpu) + "/cpufreq/cpuinfo_max_freq";
            if (!read_uint(path, values[cpu])) all_have_frequency = false;
        }

        // Do not mix kHz with scheduler-capacity units. If cpufreq is
        // incomplete, classify every online CPU using cpu_capacity instead.
        if (!all_have_frequency) {
            for (uint32_t cpu = 0; cpu < count; ++cpu) {
                if (!(result.online_mask & (uint64_t{1} << cpu))) continue;
                const std::string path = "/sys/devices/system/cpu/cpu" +
                    std::to_string(cpu) + "/cpu_capacity";
                if (!read_uint(path, values[cpu])) return CpuTopology{};
            }
        }

        uint64_t distinct[kMaxCpuIds]{};
        uint32_t distinct_count = 0;
        for (uint32_t cpu = 0; cpu < count; ++cpu) {
            if (!(result.online_mask & (uint64_t{1} << cpu))) continue;
            bool found = false;
            for (uint32_t k = 0; k < distinct_count; ++k)
                if (distinct[k] == values[cpu]) found = true;
            if (!found) distinct[distinct_count++] = values[cpu];
        }
        if (!distinct_count) return CpuTopology{};
        std::sort(distinct, distinct + distinct_count);
        result.cluster_count = distinct_count;

        for (uint32_t cpu = 0; cpu < count; ++cpu) {
            if (!(result.online_mask & (uint64_t{1} << cpu))) continue;
            result.max_frequency_khz[cpu] = all_have_frequency ? values[cpu] : 0;
            for (uint32_t k = 0; k < distinct_count; ++k) {
                if (distinct[k] == values[cpu]) {
                    result.cluster_for_cpu[cpu] = static_cast<uint8_t>(k);
                    break;
                }
            }
        }

        result.valid = true;
#endif
        return result;
    }();

    out = snapshot;
    if (!snapshot.valid) return false;

#if defined(__ANDROID__)
    struct DynamicMasks {
        uint64_t online = 0;
        uint64_t allowed = 0;
        uint32_t online_count = 0;
        uint32_t allowed_count = 0;
        bool valid = false;
    };
    static std::mutex masks_mutex;
    static DynamicMasks masks;
    static std::chrono::steady_clock::time_point last_refresh{};

    {
        std::lock_guard lock(masks_mutex);
        const auto now = std::chrono::steady_clock::now();
        // Refresh at most once per second. This follows Android cpuset and
        // thermal hotplug transitions without reading procfs/sysfs every frame.
        if (!masks.valid || now - last_refresh >= std::chrono::seconds(1)) {
            uint64_t live_online_mask = snapshot.online_mask;
            std::ifstream online_file("/sys/devices/system/cpu/online");
            std::string online_list;
            uint64_t parsed_online = 0;
            if (online_file && std::getline(online_file, online_list) &&
                parse_online_list(online_list, parsed_online))
                live_online_mask = snapshot.online_mask & parsed_online;

            uint64_t effective_mask = 0;
            if (!read_effective_cpuset(effective_mask)) {
                // Conservative fallback only: sched_getaffinity(getpid()) can
                // reflect a thread-specific pin on Android's process leader.
                cpu_set_t allowed;
                CPU_ZERO(&allowed);
                if (sched_getaffinity(getpid(), sizeof(allowed), &allowed) == 0) {
                    for (uint32_t cpu = 0; cpu < kMaxCpuIds && cpu < CPU_SETSIZE; ++cpu)
                        if (CPU_ISSET(int(cpu), &allowed)) effective_mask |= uint64_t{1} << cpu;
                }
            }

            masks = {};
            masks.online = live_online_mask;
            masks.allowed = live_online_mask & effective_mask;
            for (uint32_t cpu = 0; cpu < kMaxCpuIds; ++cpu) {
                if (masks.online & (uint64_t{1} << cpu)) ++masks.online_count;
                if (masks.allowed & (uint64_t{1} << cpu)) ++masks.allowed_count;
            }
            masks.valid = masks.online != 0 && masks.allowed != 0;
            last_refresh = now;
        }
        if (!masks.valid) return false;
        out.online_mask = masks.online;
        out.allowed_mask = masks.allowed;
        out.topology_cpu_count = masks.online_count;
        out.online_cpu_count = masks.online_count;
        out.allowed_cpu_count = masks.allowed_count;
    }
#endif
    return true;
}

} // namespace nx::device_profile
