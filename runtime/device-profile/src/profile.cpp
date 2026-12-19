#include <nx/device_profile/profile.h>

#include <mutex>

namespace nx::device_profile::internal {
bool android_identity_matches();
bool vulkan_identity_matches(const VulkanDeviceIdentity&);
}

namespace nx::device_profile {
namespace {
std::mutex g_profile_mutex;
ProfileStatus g_status{};
VulkanCapabilities g_vulkan_caps{};
}

bool initialize() {
    std::lock_guard lock(g_profile_mutex);
    g_status = {};
    g_vulkan_caps = {};
    g_status.android_identity_matched = internal::android_identity_matches();
    if (g_status.android_identity_matched)
        g_status.state = ActivationState::AndroidIdentityMatched;
    return g_status.android_identity_matched;
}

bool activate_for_device(const VulkanDeviceIdentity& device) {
    std::lock_guard lock(g_profile_mutex);
    // A recreated or reselected Vulkan device must never inherit the previous
    // device's capability snapshot while the new device is being initialized.
    g_vulkan_caps = {};
    if (!g_status.android_identity_matched) {
        g_status = {};
        g_status.android_identity_matched = internal::android_identity_matches();
    }
    g_status.vulkan_identity_matched =
        g_status.android_identity_matched && internal::vulkan_identity_matches(device);
    g_status.state = g_status.vulkan_identity_matched
        ? ActivationState::Active
        : (g_status.android_identity_matched ? ActivationState::AndroidIdentityMatched
                                             : ActivationState::Inactive);
    return g_status.state == ActivationState::Active;
}

bool is_active() {
    std::lock_guard lock(g_profile_mutex);
    return g_status.state == ActivationState::Active;
}

ProfileStatus status() {
    std::lock_guard lock(g_profile_mutex);
    return g_status;
}

void record_vulkan_capabilities(const VulkanCapabilities& capabilities) {
    std::lock_guard lock(g_profile_mutex);
    if (g_status.state == ActivationState::Active)
        g_vulkan_caps = capabilities;
}

VulkanCapabilities vulkan_capabilities() {
    std::lock_guard lock(g_profile_mutex);
    return g_status.state == ActivationState::Active ? g_vulkan_caps : VulkanCapabilities{};
}
} // namespace nx::device_profile
