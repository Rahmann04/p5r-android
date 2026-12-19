add_library(nx_device_profile STATIC
    src/profile.cpp
    src/device_identity.cpp
    src/ged_telemetry.cpp
    src/vulkan_profile.cpp
    src/cpu_topology.cpp
    src/policies.cpp
)
target_include_directories(nx_device_profile PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/integration"
)
target_compile_features(nx_device_profile PUBLIC cxx_std_20)
set_target_properties(nx_device_profile PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)

# Keep the Android profile objects on the same ARM64 baseline and optimization
# settings as the runtime shared library. The profile remains a PIC static
# archive and is linked into lib<game>.so; it must not create another .so.
if(ANDROID)
    target_compile_options(nx_device_profile PRIVATE
        -O3
        -flto=thin
        -fno-semantic-interposition
        -march=armv8-a+crypto
        -fomit-frame-pointer
        -fno-math-errno
    )
endif()
