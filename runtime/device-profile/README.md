# Redmi Pad 22081283G device profile

This module is a static library linked into the existing runtime binary. It is not a separately loaded Android shared object.

## Activation contract

The profile becomes active only when both identity gates match:

- Android: `ro.product.device=yunluo`, `ro.product.model=22081283G`.
- Selected Vulkan device: ARM vendor ID `0x13B5` and device name containing `Mali-G57`.

The profile is evaluated against the Vulkan device selected by the runtime, not merely the first GPU enumerated. If either gate fails, profile APIs return inactive/invalid results and the existing generic runtime path remains in control.

## Implemented integrations

- Read-only MediaTek GED snapshot: current/previous GPU frequency and the `gpu_utilization` tuple parsed as loading, blocking and idle percentages. The original text is retained when parsing fails. The Mali devfreq `cur_freq` fallback is intentionally excluded because this device reports a `dummy` governor, so that value may be stale.
- Vulkan capability snapshot from the already selected runtime device: dynamic rendering/state, robustness2 extension availability, subgroup-size control, ASTC LDR, compute queue, push descriptors and display timing.
- CPU topology provider based on per-core cpufreq data (with a consistent cpu_capacity fallback), live online-CPU state, and the app's effective Android cgroup cpuset. The effective cpuset and online-CPU mask are refreshed at most once per second rather than inferred from the NativeActivity leader's thread affinity, which may be pinned to LITTLE cores; leader affinity is used only as a conservative fallback when cgroup cpuset files cannot be read. Worker budgets and thread-placement masks use only CPUs that are both online and allowed to the app; disallowed/offline CPUs are excluded before sched_setaffinity calls.
- A read-only ARM HWCAP query for NEON, AES, SHA2, dot-product and I8MM. No SIMD dispatch is enabled because the current runtime has no paired, verified SIMD-specific kernels; the query is capability groundwork only.
- Rendering policy selects the existing Mali SPIR-V pass only for a matched non-legacy driver, gates GPU BC decoding on compute-queue availability, gates BC-to-ASTC compute transcoding on ASTC LDR support, and keeps DRS opt-in.
- Pipeline policy derives compiler worker count and shader-prewarm scan/in-flight budgets from validated online LITTLE-core topology. The six-A55-core Redmi Pad selects two workers; incomplete topology data falls back to one conservative worker and smaller prewarm budgets. Explicit `NX_PIPE_THREADS` and `NX_ASYNC_PIPELINES` settings retain precedence.
- Memory policy reads `MemTotal` and `MemAvailable`, records the selected Vulkan device's local/host-visible heaps and checks whether a host-cached coherent memory type exists. The persistent buffer cache remains disabled by default because its hashing/copy trade-off has not been measured on this device; explicit `NX_BUFFER_CACHE=1` enables it and uses a conservative 32 or 64 MiB budget when at least 1 GiB is available.
- Profile-only Vulkan memory selection validates every candidate against the resource's `memoryTypeBits` and required property flags. Upload allocations require host-visible coherent memory (cached is preferred only when the profile policy or explicit setting requests it); small dummy images prefer device-local memory but may use another Vulkan-compatible type. Missing compatible types or allocation/binding/mapping failures are handled without passing an invalid type index. Generic-device selection and its existing fallback behavior are unchanged.
- Thermal policy reuses the existing asynchronous Android Thermal HAL headroom signal. When reported headroom reaches the existing 0.85 threshold, optional shader prewarming is reduced; visible-frame compilation, rendering, DVFS, and thermal controls are unchanged.
- Frame-pacing policy exposes the guest 60 Hz cadence and whether the runtime successfully loaded VK_GOOGLE_display_timing. The existing presentation path measures actual timing and latency, but this profile does not alter desiredPresentTime scheduling or force the panel to 60 or 90 Hz.
- GPU busy diagnostics use GED on the matched MediaTek profile and report its loading/blocking/idle components when the tuple parses successfully; the original text remains available in the snapshot. Non-profile devices retain the existing KGSL diagnostic path.
- GPU BC decoder initialization is serialized so concurrent first-use requests cannot race while creating shared Vulkan pipelines and descriptor resources. Decode dispatch and the shared 16 MiB scratch cursor are recorded during `gpu_submit` replay under the runtime's global GPU mutex; no second decode lock is added around command recording.
- The profile-specific buffer-cache decision is deferred until the Vulkan capability snapshot is valid; an early generic fallback no longer permanently overrides the Redmi memory policy.

## Deliberately unchanged

- No writes to GED, devfreq, GPU frequency, thermal controls, or kernel nodes.
- No forced 90 Hz display mode, GPU maximum clock, disabled thermal protection, or all-core affinity.
- Existing NVN/Vulkan/SPIR-V algorithms, shader hash allowlists, ASTC/BC fallback implementations, frame submission, and generic device behavior remain authoritative.
- FP16 shader relaxation remains controlled by its existing safety gates and allowlists.
- DRS remains opt-in through the existing setting; the profile does not silently lower render resolution.
- No SIMD instruction path is selected without a verified optimized implementation and a valid runtime feature check.

## Validation still required (build not run)

Source integration and static review are in progress. It has not been compiled or run on the Redmi Pad, so runtime completion is not yet established. The following checks remain mandatory:

1. Compile the Android arm64 target and resolve any compiler/linker issues.
2. Confirm exact Android properties and selected Vulkan identity on-device.
3. Confirm GED values remain read-only and verify the loading/blocking/idle tuple against live device readings.
4. Verify CPU topology and affinity masks on the actual process cpuset.
5. Measure sustained game workloads before changing DRS tiers, cache budget, prewarm limits, or ADPF thresholds.
6. Validate rendering correctness (trees/alpha, shadows, HDR, BC/ASTC textures) and long-session thermal behavior.

Thermal-aware ADPF continues to use the existing Android performance-hint and thermal-headroom implementation; this profile does not write thermal or DVFS controls.

The generic runtime remains the fallback whenever the identity or selected GPU gate does not match.
