#pragma once
#include "costume_framework_core.h"
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace nx::p5r::costumes {
// Readers retain a stable immutable snapshot while mod roots are rescanned.
std::shared_ptr<const Registry> runtime_registry();
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots);

// Stable read-only runtime facade. Each call resolves against one retained immutable snapshot.
uint16_t resolve_equipped(Character character, uint16_t requested_item_id);
std::optional<ResolvedCostumeModel> resolve_model(uint16_t item_id);
std::optional<std::string> resolve_asset(uint16_t item_id, const std::string& asset_name);
std::optional<std::string> resolve_description(uint16_t item_id);
std::optional<std::string> resolve_bind_asset(uint16_t item_id, const std::string& virtual_path);
} // namespace nx::p5r::costumes
