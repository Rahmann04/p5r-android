#include "costume_framework_runtime.h"
#include "costume_framework_mods.h"
#include <nx/runtime.h>
namespace nx::p5r::costumes {
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots) {
    static Registry registry;
    registry = Registry{};
    const auto scan = discover_mod_entries(roots);
    nx::log("p5r costume framework: LayeredFS roots=%zu, costume candidates=%zu",
            roots.size(), scan.entries.size());
    for (const auto& warning : scan.warnings)
        nx::log("p5r costume framework: %s", warning.c_str());
}
} // namespace nx::p5r::costumes
