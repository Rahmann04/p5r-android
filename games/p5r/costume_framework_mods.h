#pragma once

#include "costume_framework_core.h"

#include <filesystem>
#include <string>
#include <vector>

namespace nx::p5r::costumes {

// Discovery-only representation. Runtime binding and registry mutation are deliberately
// separate until the Switch CRI BindFiles contract has been verified.
enum class ModEntryKind : uint8_t {
    NewOutfit,
    ExistingOutfitReplacement
};

struct ModEntry {
    Character character = Character::Joker;
    ModEntryKind kind = ModEntryKind::NewOutfit;
    std::string owner_mod;
    std::string display_name;
    std::filesystem::path costume_root;
    std::filesystem::path model_file;
    std::filesystem::path bind_root;
};

struct ModScanResult {
    std::vector<ModEntry> entries;
    std::vector<std::string> warnings;
};

// roots must be supplied low-priority first, matching hle_fs.cpp's g_mod_roots order.
// This function does not mutate Registry, install hooks, or bind files.
ModScanResult discover_mod_entries(const std::vector<std::filesystem::path>& roots);

} // namespace nx::p5r::costumes
