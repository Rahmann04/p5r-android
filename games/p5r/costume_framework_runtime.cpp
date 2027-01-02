#include "costume_framework_runtime.h"
#include "costume_framework_mods.h"
#include <nx/runtime.h>
namespace nx::p5r::costumes {
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots) {
 static Registry registry;
 registry=Registry{};
 const auto scan=discover_mod_entries(roots);
 size_t costume_sources=0,bind_sources=0,matched_overrides=0,unmatched_overrides=0,new_outfits=0;
 for(const auto& source:scan.sources){
  costume_sources+=source.has_costumes?1:0;bind_sources+=source.has_bind?1:0;
  nx::log("p5r costume framework: source=%s costumes=%s bind=%s",
   source.owner_mod.c_str(),source.has_costumes?"yes":"no",source.has_bind?"yes":"no");
 }
 for(const auto& entry:scan.entries){
  if(entry.kind==ModEntryKind::NewOutfit){++new_outfits;continue;}
  if(registry.find_game_costume(entry.character,entry.display_name))++matched_overrides;
  else ++unmatched_overrides;
 }
 nx::log("p5r costume framework: roots=%zu sources=%zu costume_sources=%zu bind_sources=%zu new_outfits=%zu built_in_overrides=%zu unmatched_override_folders=%zu",
  roots.size(),scan.sources.size(),costume_sources,bind_sources,new_outfits,matched_overrides,unmatched_overrides);
 for(const auto& warning:scan.warnings)nx::log("p5r costume framework: %s",warning.c_str());
}
}
