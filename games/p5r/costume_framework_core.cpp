#include "costume_framework_core.h"
#include <algorithm>
#include <utility>

namespace nx::p5r::costumes {

Registry::Registry() {
    for (uint8_t i = 0; i < kCharactersPerSet; ++i) {
        const auto character = static_cast<Character>(i + 1);
        const uint16_t id = item_id_for(0, character);
        game_default_ids_[i] = id;
        register_game_costume(character, id, {}, true);
    }
    register_game_costume(Character::Akechi, 0x700D, "Dark Suit", true);
}

bool Registry::register_game_costume(Character character, uint16_t item_id, std::string name,
                                     bool enabled) {
    if (index(character) >= kCharactersPerSet || !is_outfit_id(item_id))
        return false;
    CostumeRecord record;
    record.character = character;
    record.item_id = item_id;
    record.enabled = enabled;
    record.game_costume = true;
    record.name = std::move(name);
    records_.insert_or_assign(item_id, std::move(record));
    return true;
}

std::optional<uint16_t> Registry::register_mod_costume(Character character, std::string name,
                                                       std::string owner_mod,
                                                       std::string model_bind_path,
                                                       CostumeConfig config) {
    if (index(character) >= kCharactersPerSet || model_bind_path.empty())
        return std::nullopt;

    for (uint16_t slot = 0; slot < kModOutfitSets; ++slot) {
        const uint16_t set = static_cast<uint16_t>(kGameOutfitSets + slot);
        const uint16_t id = item_id_for(set, character);
        if (records_.contains(id))
            continue;

        CostumeRecord record;
        record.character = character;
        record.item_id = id;
        record.enabled = true;
        record.config = std::move(config);
        record.name = record.config.has_name ? record.config.name : std::move(name);
        record.owner_mod = std::move(owner_mod);
        record.model_bind_path = std::move(model_bind_path);
        records_.emplace(id, std::move(record));
        return id;
    }
    return std::nullopt;
}

bool Registry::update_costume(uint16_t id, const CostumeConfig& config, std::string model_bind_path) {
    auto it = records_.find(id);
    if (it == records_.end())
        return false;
    it->second.config = config;
    if (config.has_name)
        it->second.name = config.name;
    if (!model_bind_path.empty())
        it->second.model_bind_path = std::move(model_bind_path);
    return true;
}

bool Registry::set_enabled(uint16_t id, bool enabled) {
    auto it = records_.find(id);
    if (it == records_.end())
        return false;
    it->second.enabled = enabled;
    return true;
}

void Registry::set_character_asset_profile(Character character, uint8_t profile) {
    if (index(character) < kCharactersPerSet)
        character_asset_profiles_[index(character)] = profile;
}

const CostumeRecord* Registry::find(uint16_t id) const {
    const auto it = records_.find(id);
    return it == records_.end() ? nullptr : &it->second;
}

CostumeRecord* Registry::find(uint16_t id) {
    const auto it = records_.find(id);
    return it == records_.end() ? nullptr : &it->second;
}

bool Registry::is_active(uint16_t id) const {
    const CostumeRecord* costume = find(id);
    return costume && costume->enabled &&
           costume->config.character_assets == character_asset_profiles_[index(costume->character)];
}

std::vector<uint16_t> Registry::active_costumes(Character character) const {
    std::vector<uint16_t> result;
    if (index(character) >= kCharactersPerSet)
        return result;
    for (const auto& [id, costume] : records_)
        if (costume.character == character && is_active(id))
            result.push_back(id);
    return result;
}

uint16_t Registry::resolve_equipped(Character character, uint16_t id) const {
    if (index(character) >= kCharactersPerSet || is_active(id))
        return id;
    const auto active = active_costumes(character);
    const auto default_it = std::find_if(active.begin(), active.end(), [this](uint16_t candidate) {
        const CostumeRecord* costume = find(candidate);
        return costume && costume->config.is_default;
    });
    if (default_it != active.end())
        return *default_it;
    if (!active.empty())
        return active.front();
    return game_default_ids_[index(character)];
}

}  // namespace nx::p5r::costumes
