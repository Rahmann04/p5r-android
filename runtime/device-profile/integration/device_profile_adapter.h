#pragma once
#include <cstdint>
namespace nx::device_profile::integration {
bool activate_for_vulkan(const char* device_name, uint32_t vendor_id, uint32_t device_id,
                         uint32_t driver_version, uint32_t api_version);
} // namespace nx::device_profile::integration
