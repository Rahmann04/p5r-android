#pragma once
#include "costume_framework_core.h"
#include <filesystem>
#include <map>
#include <utility>
#include <cstdint>
#include <string>
#include <vector>
namespace nx::p5r::costumes {
enum class ModEntryKind:uint8_t{NewOutfit,ExistingOutfitReplacement};
struct ModSource{std::string owner_mod;std::filesystem::path mod_root,costumes_root,bind_root,costumes_bind_root,characters_root;bool has_costumes=false,has_bind=false,has_character_assets=false;
 std::map<std::string,std::filesystem::path> global_bind_assets;
 std::map<std::pair<uint8_t,uint8_t>,std::map<std::string,std::filesystem::path>> character_assets;};
struct ModEntry{
 Character character=Character::Joker;ModEntryKind kind=ModEntryKind::NewOutfit;
 std::string owner_mod,display_name;
 std::filesystem::path costume_root,model_file,config_file,description_file,bind_root;
 CostumeConfig config;bool config_valid=false;
 std::map<std::string,std::filesystem::path> assets;
 // Files below the PC framework's per-costume bind/ directory, keyed by CRI-relative path.
 std::map<std::string,std::filesystem::path> bind_assets;
};
struct ModScanResult{std::vector<ModSource> sources;std::vector<ModEntry> entries;std::vector<std::string>warnings;};
ModScanResult discover_mod_entries(const std::vector<std::filesystem::path>& roots);
}
