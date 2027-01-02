#pragma once
#include "costume_framework_core.h"
#include <filesystem>
#include <map>
#include <string>
#include <vector>
namespace nx::p5r::costumes {
enum class ModEntryKind : uint8_t { NewOutfit, ExistingOutfitReplacement };
struct ModSource {
 std::string owner_mod;
 std::filesystem::path mod_root, costumes_root, bind_root;
 bool has_costumes = false, has_bind = false;
};
struct ModEntry {
 Character character = Character::Joker;
 ModEntryKind kind = ModEntryKind::NewOutfit;
 std::string owner_mod, display_name;
 std::filesystem::path costume_root, model_file, config_file, description_file, bind_root;
 std::map<std::string, std::filesystem::path> assets;
};
struct ModScanResult {
 std::vector<ModSource> sources;
 std::vector<ModEntry> entries;
 std::vector<std::string> warnings;
};
// roots are low-priority first, matching LayeredFS / Multi-CPK load order.
ModScanResult discover_mod_entries(const std::vector<std::filesystem::path>& roots);
} // namespace nx::p5r::costumes
