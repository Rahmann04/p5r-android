#include "device_profile_adapter.h"
#include <nx/device_profile/profile.h>
namespace nx::device_profile::integration {
bool activate_for_vulkan(const char* name, uint32_t vendor, uint32_t device,
                         uint32_t driver, uint32_t api) {
    return nx::device_profile::activate_for_device({name, vendor, device, driver, api});
}
} // namespace nx::device_profile::integration
