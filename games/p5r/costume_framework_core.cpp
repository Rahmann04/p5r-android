#include "costume_framework_core.h"

#include <algorithm>
#include <cctype>
#include <array>
#include <string_view>
#include <utility>

namespace nx::p5r::costumes {
namespace {

constexpr std::array<std::string_view, 27> kGameSetNames = {
    "Default", "Summer Uniform", "Winter Uniform", "Summer Clothes", "Winter Clothes",
    "Tracksuit", "Swimsuit", "Loungewear", "Gekkoukan High", "Yasogami High",
    "St. Hermelin High", "Seven Sisters High", "Catherine", "Karukozaka High",
    "Butler Suit", "Christmas Outfit", "Dancewear", "Shadow Ops Uniform", "Samurai Garb",
    "Yumizuki High", "Starlight Outfit", "Moonlight Outfit", "Ultramarine Outfit",
    "Featherman Suit", "Demonica Head", "Demonica Suit", "New Cinema Outfit"
};

std::string canonical_bind_path(const std::string& path) {
    if (path.empty() || path.front() == '/' || path.front() == '\\')
        return {};
    std::string result;
    result.reserve(path.size());
    bool component_empty = true;
    std::string component;
    auto finish_component = [&]() {
        if (component.empty() || component == "." || component == "..")
            return false;
        component.clear();
        return true;
    };
    for (unsigned char raw : path) {
        char c = raw == '\\' ? '/' : static_cast<char>(raw);
        if (c == '/') {
            if (!finish_component()) return {};
            result.push_back('/');
            component_empty = true;
            continue;
        }
        if (c == ':' || raw < 0x20) return {};
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        component.push_back(c);
        result.push_back(c);
        component_empty = false;
    }
    if (component_empty || !finish_component()) return {};
    return result;
}

std::string canonical_asset_key(std::string key) {
    for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return key;
}

std::string default_name(Character c) {
    switch (c) {
        case Character::Joker: return "Phantom Suit";
        case Character::Ryuji: return "Pirate Armor";
        case Character::Morgana: return "Morgana Classic";
        case Character::Ann: return "Red Latex Suit";
        case Character::Yusuke: return "Outlaw's Attire";
        case Character::Makoto: return "Metal Rider";
        case Character::Haru: return "Musketeer Suit";
        case Character::Futaba: return "Cyber Gear";
        case Character::Akechi: return "Prince Suit";
        case Character::Sumire: return "Black Leotard";
    }
    return {};
}

std::string catherine_name(Character c) {
    switch (c) {
        case Character::Joker: return "Vincent's Outfit";
        case Character::Ryuji: return "Orlando's Fashion";
        case Character::Morgana: return "Stray Sheep Suit";
        case Character::Ann: return "Catherine's Cami";
        case Character::Yusuke: return "Johnny's Coat";
        case Character::Makoto: return "Katherine's Outfit";
        case Character::Haru: return "Erica's Uniform";
        case Character::Futaba: return "Toby's Overalls";
        case Character::Akechi: return "Boss's Suit";
        case Character::Sumire: return "Rin's One Piece";
    }
    return {};
}

std::string butler_name(Character c) {
    return c == Character::Joker || c == Character::Ryuji ||
           c == Character::Yusuke || c == Character::Akechi
        ? "Butler Suit" : "Maid Uniform";
}

std::string yumizuki_name(Character c) {
    switch (c) {
        case Character::Joker:
        case Character::Ryuji:
        case Character::Yusuke: return "Yumizuki High";
        case Character::Morgana: return "Gouto Costume";
        case Character::Akechi: return "Imperial Uniform";
        case Character::Ann:
        case Character::Makoto:
        case Character::Haru:
        case Character::Futaba:
        case Character::Sumire: return "Ouran High";
    }
    return {};
}

std::string game_costume_name(Character c, uint16_t set) {
    if (set == 0) return default_name(c);
    if (set == 12) return catherine_name(c);
    if (set == 14) return butler_name(c);
    if (set == 19) return yumizuki_name(c);

    if (c == Character::Morgana) {
        switch (set) {
            case 8: return "Aigis Costume";
            case 9: return "Teddie Costume";
            case 10: return "Trish Costume v1";
            case 11: return "Trish Costume v2";
            case 18: return "Burroughs Costume";
            case 22: return "Long Nose Outfit";
            default: break;
        }
    }
    if (set == 10) return "St. Hermelin High";
    if (c == Character::Akechi) {
        if (set == 11) return "Kasugayama High";
        if (set == 13) return "Hazama's Uniform";
    }
    return std::string(kGameSetNames[set]);
}

bool game_costume_enabled(Character c, uint16_t set) {
    if (c == Character::Morgana &&
        (set == 1 || set == 2 || set == 3 || set == 4 || set == 5 || set == 6))
        return false;
    if (c == Character::Akechi && (set == 3 || set == 6))
        return false;
    if (c == Character::Futaba && (set == 1 || set == 2))
        return false;
    if (c == Character::Sumire && set == 20)
        return false;
    if (set == 7 && c != Character::Joker)
        return false;
    if (set == 19 || set == 21)
        return false;
    return true;
}

}  // namespace

Registry::Registry() {
    for (uint16_t set = 0; set < kGameOutfitSets; ++set) {
        for (uint8_t i = 0; i < kCharactersPerSet; ++i) {
            const auto character = static_cast<Character>(i + 1);
            const uint16_t id = item_id_for(set, character);
            if (set == 0)
                game_default_ids_[i] = id;
            register_game_costume(character, id, game_costume_name(character, set),
                                  game_costume_enabled(character, set));
        }
    }
    // The PC framework exposes Akechi's Dark Suit as a special reserved entry.
    register_game_costume(Character::Akechi, 0x700D, "Dark Suit", true);
}

bool Registry::register_game_costume(Character character, uint16_t item_id, std::string name,
                                     bool enabled) {
    if (index(character) >= kCharactersPerSet || !is_virtual_outfit_entry_id(item_id))
        return false;
    CostumeRecord record;
    record.character = character;
    record.item_id = item_id;
    record.enabled = enabled;
    record.game_costume = true;
    record.name = name;
    record.catalog_name = std::move(name);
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

bool Registry::apply_mod_metadata(uint16_t id, const std::string& owner_mod,
                                    const CostumeConfig& config, const std::string& model_bind_path,
                                    const std::string& model_file_path,
                                    const std::string& description_path, const std::string& bind_root,
                                    const std::map<std::string, std::string>& assets,
                                    bool has_config,
                                    const std::map<std::string, std::string>& bind_assets,
                                    const std::map<std::string, std::string>& asset_bind_paths) {
    auto it = records_.find(id);
    if (it == records_.end())
        return false;
    CostumeRecord& record = it->second;
    record.owner_mod = owner_mod;
    if (has_config) record.config = config;
    if (has_config && config.has_name)
        record.name = config.name;
    if (!model_bind_path.empty())
        record.model_bind_path = model_bind_path;
    if (!model_file_path.empty())
        record.model_file_path = model_file_path;
    if (!description_path.empty())
        record.description_path = description_path;
    if (!bind_root.empty())
        record.bind_root = bind_root;
    for (const auto& [name, path] : assets) {
        const std::string key = canonical_asset_key(name);
        if (!key.empty()) record.assets.insert_or_assign(key, path);
    }
    for (const auto& [name, virtual_path] : asset_bind_paths) {
        const std::string key = canonical_asset_key(name);
        const std::string safe_path = canonical_bind_path(virtual_path);
        if (!key.empty() && !safe_path.empty()) record.asset_bind_paths.insert_or_assign(key, virtual_path);
    }
    for (const auto& [virtual_path, host_path] : bind_assets) {
        const std::string key = canonical_bind_path(virtual_path);
        if (!key.empty()) record.bind_assets.insert_or_assign(key, host_path);
    }
    return true;
}

void Registry::apply_character_assets(Character character, uint8_t profile, const std::map<std::string, std::string>& assets) {
    if (index(character) >= kCharactersPerSet || profile > 16) return;
    auto& destination = character_assets_[index(character)][profile];
    for (const auto& [virtual_path, host_path] : assets) {
        const std::string key = canonical_bind_path(virtual_path);
        if (!key.empty()) destination.insert_or_assign(key, host_path);
    }
}
std::optional<std::string> Registry::resolve_character_asset(Character character, uint8_t profile, const std::string& virtual_path) const {
    if (index(character) >= kCharactersPerSet || profile > 16) return std::nullopt;
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    const auto& profiles = character_assets_[index(character)];
    const auto selected = profiles.find(profile);
    if (selected == profiles.end()) return std::nullopt;
    const auto asset = selected->second.find(key);
    return asset == selected->second.end() ? std::nullopt : std::optional<std::string>(asset->second);
}
void Registry::apply_global_bind_assets(const std::map<std::string, std::string>& assets) {
    for (const auto& [virtual_path, host_path] : assets) {
        const std::string key = canonical_bind_path(virtual_path);
        if (!key.empty()) global_bind_assets_.insert_or_assign(key, host_path);
    }
}

std::optional<ResolvedCostumeModel> Registry::resolve_model(uint16_t costume_id) const {
    const CostumeRecord* costume = find(costume_id);
    if (!costume || costume->model_bind_path.empty() || costume->model_file_path.empty())
        return std::nullopt;
    return ResolvedCostumeModel{costume->model_bind_path, costume->model_file_path};
}

std::optional<ResolvedModelBinding> Registry::resolve_model_binding(const std::string& virtual_path) const {
    // The generated model path is a stronger equipment signal than guessing that a
    // packed formatter argument is an item ID. Resolve only exact registered paths
    // belonging to currently active costumes; reject ambiguous ownership.
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    std::optional<ResolvedModelBinding> match;
    for (const auto& [id, costume] : records_) {
        if (!costume.enabled || !is_active(id) || costume.model_bind_path.empty() ||
            costume.model_file_path.empty())
            continue;
        if (canonical_bind_path(costume.model_bind_path) != key)
            continue;
        if (match && (match->item_id != id || match->host_path != costume.model_file_path))
            return std::nullopt;
        match = ResolvedModelBinding{costume.character, id, costume.model_file_path};
    }
    return match;
}

std::optional<std::string> Registry::resolve_model_file(const std::string& virtual_path) const {
    const auto binding = resolve_model_binding(virtual_path);
    return binding ? std::optional<std::string>(binding->host_path) : std::nullopt;
}

std::optional<std::string> Registry::resolve_asset(uint16_t costume_id,
                                                   const std::string& asset_name) const {
    const CostumeRecord* costume = find(costume_id);
    if (!costume || asset_name.empty()) return std::nullopt;
    const std::string key = canonical_asset_key(asset_name);
    const auto asset = costume->assets.find(key);
    return asset == costume->assets.end() ? std::nullopt : std::optional<std::string>(asset->second);
}

std::optional<ResolvedCostumeAsset> Registry::resolve_asset_binding(
    uint16_t costume_id, const std::string& asset_name) const {
    const CostumeRecord* costume = find(costume_id);
    if (!costume || asset_name.empty() || !is_active(costume_id)) return std::nullopt;
    const std::string key = canonical_asset_key(asset_name);
    const auto asset = costume->assets.find(key);
    if (asset == costume->assets.end()) return std::nullopt;
    const auto bind = costume->asset_bind_paths.find(key);
    if (bind == costume->asset_bind_paths.end()) return std::nullopt;
    return ResolvedCostumeAsset{costume->character, costume_id, bind->second, asset->second};
}

std::optional<ResolvedCostumeAsset> Registry::resolve_asset_file(const std::string& virtual_path) const {
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    std::optional<ResolvedCostumeAsset> match;
    for (const auto& [id, costume] : records_) {
        if (!is_active(id)) continue;
        for (const auto& [asset_name, bind_path] : costume.asset_bind_paths) {
            if (canonical_bind_path(bind_path) != key) continue;
            const auto host = costume.assets.find(asset_name);
            if (host == costume.assets.end()) continue;
            if (match && (match->item_id != id || match->host_path != host->second)) return std::nullopt;
            match = ResolvedCostumeAsset{costume.character, id, bind_path, host->second};
        }
    }
    return match;
}

std::optional<std::string> Registry::resolve_description(uint16_t costume_id) const {
    const CostumeRecord* costume = find(costume_id);
    if (!costume || costume->description_path.empty()) return std::nullopt;
    return costume->description_path;
}

std::optional<std::string> Registry::resolve_costume_bind_asset(uint16_t costume_id,
                                                               const std::string& virtual_path) const {
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    const CostumeRecord* costume = find(costume_id);
    if (!costume) return std::nullopt;
    const auto local = costume->bind_assets.find(key);
    return local == costume->bind_assets.end() ? std::nullopt : std::optional<std::string>(local->second);
}

std::optional<std::string> Registry::resolve_bind_asset(uint16_t costume_id,
                                                       const std::string& virtual_path) const {
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    if (const CostumeRecord* costume = find(costume_id)) {
        const auto local = costume->bind_assets.find(key);
        if (local != costume->bind_assets.end())
            return local->second;
    }
    const auto global = global_bind_assets_.find(key);
    if (global != global_bind_assets_.end())
        return global->second;
    return std::nullopt;
}

std::optional<std::string> Registry::resolve_global_bind_asset(const std::string& virtual_path) const {
    const std::string key = canonical_bind_path(virtual_path);
    if (key.empty()) return std::nullopt;
    const auto asset = global_bind_assets_.find(key);
    return asset == global_bind_assets_.end() ? std::nullopt : std::optional<std::string>(asset->second);
}

bool Registry::set_enabled(uint16_t id, bool enabled) {
    auto it = records_.find(id);
    if (it == records_.end())
        return false;
    it->second.enabled = enabled;
    return true;
}

void Registry::set_character_asset_profile(Character character, uint8_t profile) {
    if (index(character) < kCharactersPerSet && profile <= 16)
        character_asset_profiles_[index(character)] = profile;
}
uint8_t Registry::character_asset_profile(Character character) const {
    return index(character) < kCharactersPerSet ? character_asset_profiles_[index(character)] : 0;
}

std::optional<uint16_t> Registry::find_game_costume(Character character, const std::string& catalog_name) const {
    auto normalize = [](std::string value) {
        for (char& c : value) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return value;
    };
    const std::string wanted = normalize(catalog_name);
    for (const auto& [id, record] : records_)
        if (record.game_costume && record.character == character && normalize(record.catalog_name) == wanted)
            return id;
    return std::nullopt;
}

const CostumeRecord* Registry::find(uint16_t id) const {
    const auto it = records_.find(id);
    return it == records_.end() ? nullptr : &it->second;
}

CostumeRecord* Registry::find(uint16_t id) {
    const auto it = records_.find(id);
    return it == records_.end() ? nullptr : &it->second;
}


std::optional<std::string> Registry::resolve_item_name(uint16_t item_id) const {
    if (!is_outfit_id(item_id)) return std::nullopt;
    const CostumeRecord* costume = find(item_id);
    if (!costume) return std::string("UNUSED (Equipping will break game!)");
    if (costume->config.has_name && !costume->config.name.empty())
        return costume->config.name;
    if (is_mod_outfit_id(item_id) && !costume->name.empty())
        return costume->name;
    // Built-in outfits retain the game's NAME.TBL text unless explicitly renamed.
    return std::nullopt;
}

int Registry::resolve_item_count(uint16_t item_id, int original_count, bool unlock_all_items) const {
    if (unlock_all_items) return 1;
    if (!is_outfit_id(item_id)) return original_count;
    return is_active(item_id) ? 1 : 0;
}

bool Registry::should_write_item_count(uint16_t item_id) const {
    return !is_outfit_id(item_id);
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
    if (index(character) >= kCharactersPerSet)
        return id;
    const CostumeRecord* requested = find(id);
    if (requested && requested->character == character && is_active(id))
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
