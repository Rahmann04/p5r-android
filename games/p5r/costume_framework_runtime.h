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
// Select a character asset profile: 0 = default, 1..16 = framework slots.
// Selection survives mod-root rescans and is published as an immutable snapshot.
bool set_character_asset_profile(Character character, uint8_t profile);
uint8_t selected_character_asset_profile(Character character);

// Stable read-only runtime facade. Each call resolves against one retained immutable snapshot.
uint16_t resolve_equipped(Character character, uint16_t requested_item_id);
// Native LoadAsset key parity: PC GetCostumeModelId maps an outfit set to set+150.
// The Switch formatter supplies the character and this model ID separately.
uint16_t resolve_costume_item_from_model_request(Character character, uint32_t model_id);
// PC presentation/inventory adapters. Null item name means preserve the game's NAME.TBL result.
std::optional<std::string> resolve_item_name(uint16_t item_id);
int resolve_item_count(uint16_t item_id, int original_count, bool unlock_all_items=false);
bool should_write_item_count(uint16_t item_id);
// Normalize an equipped costume after a save load and publish it for subsequent asset requests.
uint16_t set_equipped_costume(Character character, uint16_t requested_item_id);
uint16_t normalize_loaded_equipped_costume(Character character, uint16_t loaded_item_id);
uint16_t observed_equipped_costume(Character character);
// PC EmtGapHook compatibility: Morgana mod outfits use the stable EMT/GAP model slot 51.
int resolve_emt_gap_model_id(Character character, int original_model_id);
// PC EquippedItemHook GAP compatibility: maps large mod IDs into rotating safe sets 28-31.
uint16_t resolve_gap_outfit_item_id(Character character, uint16_t current_item_id);
 // Combined PC EquippedItemHook + EmtGapHook result for native GAP/EMT path builders.
 int resolve_gap_model_id(Character character, int original_model_id);
std::optional<ResolvedCostumeModel> resolve_model(uint16_t item_id);
// Resolve a character's current model after applying the PC-compatible invalid/disabled-ID fallback.
std::optional<ResolvedCostumeModel> resolve_equipped_model(Character character, uint16_t equipped_item_id);
std::optional<std::string> resolve_asset(uint16_t item_id, const std::string& asset_name);
// Resolve an optional costume payload using the same equipped-ID fallback as the PC framework.
std::optional<std::string> resolve_equipped_asset(Character character, uint16_t equipped_item_id,
                                                   const std::string& asset_name);
std::optional<ResolvedCostumeAsset> resolve_equipped_asset_binding(Character character,
                                                                    uint16_t equipped_item_id,
                                                                    const std::string& asset_name);
std::optional<std::string> resolve_description(uint16_t item_id);
std::optional<std::string> resolve_bind_asset(uint16_t item_id, const std::string& virtual_path);
std::optional<std::string> resolve_global_bind_asset(const std::string& virtual_path);
// Resolve global bind assets first, then an unambiguous selected character-profile asset.
std::optional<std::string> resolve_runtime_asset(const std::string& virtual_path);
// Publish a costume ID observed at the native character-model path request.
void publish_equipped_costume(Character character, uint16_t item_id);
// Resolves a generated costume GMD path through the same immutable registry snapshot.
std::optional<ResolvedModelBinding> resolve_runtime_model_binding(const std::string& virtual_path);
std::optional<std::string> resolve_runtime_model_file(const std::string& virtual_path);
// Resolve a path in the context of one character's equipped costume: costume-local bind,
// global bind, then the selected character asset profile.
std::optional<std::string> resolve_costume_runtime_asset(Character character, uint16_t equipped_item_id,
                                                          const std::string& virtual_path);
std::optional<std::string> resolve_character_asset(Character character, uint8_t profile, const std::string& virtual_path);
std::optional<std::string> resolve_character_asset(Character character, const std::string& virtual_path);
} // namespace nx::p5r::costumes
