#include <nx/device_profile/profile.h>

#include <fstream>
#include <string>

namespace nx::device_profile {

bool get_rendering_policy(RenderingPolicy& out) {
    out = {};
    if (!is_active()) return false;

    // Do not cache an invalid first read: Vulkan capabilities are recorded
    // later in device initialization, after the Android/GPU identity gate.
    const VulkanCapabilities caps = vulkan_capabilities();
    if (!has_valid_vulkan_capabilities(caps)) return false;

    RenderingPolicy value{};
    value.allow_mali_spirv_profile = !caps.mali_legacy_driver;
    value.prefer_native_astc = caps.astc_ldr;
    value.allow_gpu_bc_decode = caps.compute_queue;
    value.allow_dynamic_state = caps.dynamic_state && !caps.mali_legacy_driver;
    value.allow_dynamic_resolution = true;
    // The legacy Mali driver on this matched device is heavily GPU-bound in P5R.
    // Enable 3D-only DRS by default for this profile, while explicit NX_DRS=0
    // or a user setting still disables it. Start one tier below native to avoid
    // the measured first-scene GPU overload in the device log.
    value.enable_dynamic_resolution_by_default = caps.mali_legacy_driver;
    value.dynamic_resolution_initial_tier = caps.mali_legacy_driver ? 1u : 0u;
    value.allow_async_pipeline_compile = true;

    // Use a conservative worker budget if topology data is unavailable.
    value.pipeline_worker_count = 1;
    value.prewarm_scan_limit = 48;
    value.prewarm_inflight_limit = 4;
    value.prewarm_budget_ns = 400000;

    CpuTopology topology{};
    if (query_cpu_topology(topology) && topology.valid && topology.cluster_count >= 2 &&
        topology.allowed_cpu_count >= 2) {
        uint32_t little_cores = 0;
        for (uint32_t cpu = 0; cpu < kMaxCpuIds; ++cpu) {
            if ((topology.allowed_mask & (uint64_t{1} << cpu)) &&
                topology.cluster_for_cpu[cpu] == 0)
                ++little_cores;
        }
        if (little_cores >= 4) {
            value.pipeline_worker_count = 2;
            value.prewarm_scan_limit = 96;
            value.prewarm_inflight_limit = 8;
            value.prewarm_budget_ns = 800000;
        } else if (little_cores < 2) {
            // Keep one worker available for tasks that require asynchronous
            // compilation; reduce prewarming rather than creating a zero-worker
            // pool that could leave queued pipeline tasks permanently pending.
            value.pipeline_worker_count = 1;
            value.prewarm_scan_limit = 16;
            value.prewarm_inflight_limit = 1;
            value.prewarm_budget_ns = 200000;
            value.allow_async_pipeline_compile = false;
        }
    }

    value.valid = true;
    out = value;
    return true;
}

bool get_memory_policy(MemoryPolicy& out) {
    out = {};
    if (!is_active()) return false;

#if defined(__ANDROID__)
    // Read on demand: an early call before Vulkan capability capture must not
    // permanently cache an incomplete memory policy.
    std::ifstream meminfo("/proc/meminfo");
    if (!meminfo) return false;

    MemoryPolicy value{};
    std::string key;
    uint64_t amount = 0;
    std::string unit;
    while (meminfo >> key >> amount >> unit) {
        if (key == "MemTotal:")
            value.total_ram_mb = static_cast<uint32_t>(amount / 1024);
        else if (key == "MemAvailable:")
            value.available_ram_mb = static_cast<uint32_t>(amount / 1024);
        if (value.total_ram_mb && value.available_ram_mb) break;
    }
    if (!value.total_ram_mb) return false;

    const VulkanCapabilities vk = vulkan_capabilities();
    if (!has_valid_vulkan_capabilities(vk)) return false;
    value.gpu_device_local_mb = static_cast<uint32_t>(vk.device_local_heap_bytes >> 20);
    value.gpu_host_visible_mb = static_cast<uint32_t>(vk.host_visible_heap_bytes >> 20);
    value.prefer_host_cached_upload = vk.host_cached_coherent_available;
    // BufferCache remains opt-in until this device has measured in-game
    // evidence that its hashing/copy trade-off beats the upload ring. Keep a
    // conservative budget available only when NX_BUFFER_CACHE=1 is explicit.
    value.buffer_cache_budget_mb = value.available_ram_mb >= 2048 ? 64u
                                   : value.available_ram_mb >= 1024 ? 32u : 0u;
    value.allow_buffer_cache = false;
    value.valid = true;
    out = value;
    return true;
#else
    return false;
#endif
}

bool get_frame_pacing_policy(FramePacingPolicy& out) {
    out = {};
    if (!is_active()) return false;

    const VulkanCapabilities caps = vulkan_capabilities();
    if (!has_valid_vulkan_capabilities(caps)) return false;
    out.target_refresh_hz = 60; // guest VI cadence; this does not force panel refresh rate.
    out.target_fps = 60;
    out.use_display_timing = caps.display_timing;
    out.valid = true;
    return true;
}

} // namespace nx::device_profile
