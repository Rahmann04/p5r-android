#pragma once

#include <cstdint>

namespace nx::device_profile {

constexpr uint32_t kMaxCpuIds = 64;

enum class ActivationState : uint8_t { Inactive, AndroidIdentityMatched, Active };

struct VulkanDeviceIdentity {
    const char* device_name = nullptr;
    uint32_t vendor_id = 0;
    uint32_t device_id = 0;
    uint32_t driver_version = 0;
    uint32_t api_version = 0;
};

struct ProfileStatus {
    ActivationState state = ActivationState::Inactive;
    bool android_identity_matched = false;
    bool vulkan_identity_matched = false;
};

struct GedSnapshot {
    uint32_t current_frequency_khz = 0;
    uint32_t previous_frequency_khz = 0;
    char raw_gpu_utilization[64]{};
    uint32_t gpu_loading_percent = 0;
    uint32_t gpu_blocking_percent = 0;
    uint32_t gpu_idle_percent = 0;
    bool has_current_frequency = false;
    bool has_previous_frequency = false;
    bool has_raw_gpu_utilization = false;
    bool has_gpu_utilization_components = false;
};

struct VulkanCapabilities {
    uint32_t api_version = 0;
    uint32_t driver_version = 0;
    uint32_t vendor_id = 0;
    uint32_t device_id = 0;
    uint32_t max_push_descriptors = 0;
    uint64_t device_local_heap_bytes = 0;
    uint64_t host_visible_heap_bytes = 0;
    bool dynamic_rendering = false;
    bool dynamic_state = false;
    bool mali_legacy_driver = false;
    bool compute_queue = false;
    bool robustness2_extension = false;
    bool subgroup_size_control = false;
    bool astc_ldr = false;
    bool push_descriptors = false;
    bool display_timing = false;
    bool host_cached_coherent_available = false;
};

struct CpuFeatures {
    bool neon = false;
    bool aes = false;
    bool sha2 = false;
    bool dot_product = false;
    bool i8mm = false;
};

struct CpuTopology {
    uint32_t online_cpu_count = 0;
    uint32_t topology_cpu_count = 0;
    uint32_t cluster_count = 0;
    uint64_t online_mask = 0;
    uint64_t allowed_mask = 0;
    uint32_t allowed_cpu_count = 0;
    uint64_t max_frequency_khz[kMaxCpuIds]{};
    uint8_t cluster_for_cpu[kMaxCpuIds]{};
    bool valid = false;
};

struct RenderingPolicy {
    bool valid = false;
    bool allow_mali_spirv_profile = false;
    bool prefer_native_astc = false;
    bool allow_gpu_bc_decode = false;
    bool allow_dynamic_state = false;
    bool allow_dynamic_resolution = false;
    bool enable_dynamic_resolution_by_default = false;
    uint32_t dynamic_resolution_initial_tier = 0;
    bool allow_async_pipeline_compile = false;
    uint32_t pipeline_worker_count = 0;
    uint32_t prewarm_scan_limit = 0;
    uint32_t prewarm_inflight_limit = 0;
    uint32_t prewarm_budget_ns = 0;
};

struct MemoryPolicy {
    bool valid = false;
    uint32_t upload_budget_mb = 0;
    uint32_t total_ram_mb = 0;
    uint32_t available_ram_mb = 0;
    uint32_t buffer_cache_budget_mb = 0;
    uint32_t gpu_device_local_mb = 0;
    uint32_t gpu_host_visible_mb = 0;
    bool prefer_host_cached_upload = false;
    bool allow_buffer_cache = false;
};

struct FramePacingPolicy {
    bool valid = false;
    uint32_t target_refresh_hz = 0;
    uint32_t target_fps = 60;
    bool use_display_timing = false;
};

bool initialize();
bool activate_for_device(const VulkanDeviceIdentity& device);
bool is_active();
ProfileStatus status();

bool read_ged_snapshot(GedSnapshot& out);
bool has_valid_vulkan_capabilities(const VulkanCapabilities& capabilities);
void record_vulkan_capabilities(const VulkanCapabilities& capabilities);
VulkanCapabilities vulkan_capabilities();
bool query_cpu_topology(CpuTopology& out);
bool query_cpu_features(CpuFeatures& out);
bool get_rendering_policy(RenderingPolicy& out);
bool get_memory_policy(MemoryPolicy& out);
bool get_frame_pacing_policy(FramePacingPolicy& out);

} // namespace nx::device_profile
