#pragma once

#include "costume_framework_core.h"
#include <filesystem>
#include <string>
#include <vector>

namespace nx::p5r::costumes {
enum class ModEntryKind : uint8_t { NewOutfit, ExistingOutfitReplacement };

// Independent source record per active LayeredFS mod root.
struct ModSource {
    std::string owner_mod;
    std::filesystem::path mod_root, costumes_root, bind_root;
    bool has_costumes = false;
    bool has_bind = false;
};
struct ModEntry {
    Character character = Character::Joker;
    ModEntryKind kind = ModEntryKind::NewOutfit;
    std::string owner_mod, display_name;
    std::filesystem::path costume_root, model_file, bind_root;
};
struct ModScanResult {
    std::vector<ModSource> sources;
    std::vector<ModEntry> entries;
    std::vector<std::string> warnings;
};

// Roots are low-priority first. Discovery is independent of Multi-CPK mounting.
ModScanResult discover_mod_entries(const std::vector<std::filesystem::path>& roots);
} // namespace nx::p5r::costumes
