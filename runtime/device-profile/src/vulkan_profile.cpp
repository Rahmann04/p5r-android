#include <nx/device_profile/profile.h>

namespace nx::device_profile {

// A profile capability snapshot is valid only after the selected physical device's
// Vulkan properties have been captured. Identity matching alone is not enough.
bool has_valid_vulkan_capabilities(const VulkanCapabilities& capabilities) {
    return capabilities.vendor_id == 0x13B5 && capabilities.api_version != 0;
}

} // namespace nx::device_profile
