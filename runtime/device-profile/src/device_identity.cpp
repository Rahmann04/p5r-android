#include <nx/device_profile/profile.h>

#include <cstring>

#if defined(__ANDROID__)
#include <sys/system_properties.h>
#endif

namespace nx::device_profile::internal {

bool android_identity_matches() {
#if defined(__ANDROID__)
    char device[PROP_VALUE_MAX]{};
    char model[PROP_VALUE_MAX]{};
    if (__system_property_get("ro.product.device", device) <= 0 ||
        __system_property_get("ro.product.model", model) <= 0)
        return false;

    return std::strcmp(device, "yunluo") == 0 &&
           std::strcmp(model, "22081283G") == 0;
#else
    return false;
#endif
}

bool vulkan_identity_matches(const VulkanDeviceIdentity& gpu) {
    return gpu.device_name != nullptr &&
           gpu.vendor_id == 0x13B5 &&
           std::strstr(gpu.device_name, "Mali-G57") != nullptr;
}

} // namespace nx::device_profile::internal
