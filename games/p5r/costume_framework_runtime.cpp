#include "costume_framework_runtime.h"
#include "costume_framework_mods.h"
#include <nx/runtime.h>

namespace nx::p5r::costumes {
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots) {
    static Registry registry;
    registry = Registry{};
    const auto scan = discover_mod_entries(roots);
    size_t costume_sources = 0, bind_sources = 0;
    for (const auto& source : scan.sources) {
        costume_sources += source.has_costumes ? 1 : 0;
        bind_sources += source.has_bind ? 1 : 0;
        nx::log("p5r costume framework: source=%s costumes=%s bind=%s",
                source.owner_mod.c_str(), source.has_costumes ? "yes" : "no",
                source.has_bind ? "yes" : "no");
    }
    nx::log("p5r costume framework: roots=%zu sources=%zu costume_sources=%zu bind_sources=%zu candidates=%zu",
            roots.size(), scan.sources.size(), costume_sources, bind_sources, scan.entries.size());
    for (const auto& warning : scan.warnings)
        nx::log("p5r costume framework: %s", warning.c_str());
}
} // namespace nx::p5r::costumes
