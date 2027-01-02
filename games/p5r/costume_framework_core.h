#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace nx::p5r::costumes {

enum class Character : uint8_t {
    Joker = 1, Ryuji, Morgana, Ann, Yusuke, Makoto, Haru, Futaba, Akechi, Sumire
};

struct CostumeConfig {
    std::string name;
    bool has_name = false;
    bool is_default = false;
    uint8_t character_assets = 0;
};

struct CostumeRecord {
    Character character = Character::Joker;
    uint16_t item_id = 0;
    bool enabled = false;
    bool game_costume = false;
    CostumeConfig config;
    std::string name;
    std::string owner_mod;
    std::string model_bind_path;
};

class Registry {
public:
    static constexpr uint16_t kOutfitBase = 0x7000;
    static constexpr uint16_t kFirstRegularOutfit = 0x7010;
    static constexpr uint16_t kGameOutfitSets = 27;
    static constexpr uint16_t kModOutfitSets = 256;
    static constexpr uint16_t kCharactersPerSet = 10;
    static constexpr uint16_t kFirstModOutfit =
        kFirstRegularOutfit + kGameOutfitSets * kCharactersPerSet;

    Registry();
    static constexpr bool is_outfit_id(uint32_t id) { return id >= 0x7000 && id < 0x8000; }
    static constexpr bool is_mod_outfit_id(uint32_t id) {
        return id >= kFirstModOutfit &&
               id < kFirstRegularOutfit + (kGameOutfitSets + kModOutfitSets) * kCharactersPerSet;
    }
    static constexpr uint16_t item_id_for(uint16_t set, Character character) {
        return static_cast<uint16_t>(kFirstRegularOutfit + set * kCharactersPerSet +
                                     static_cast<uint8_t>(character) - 1);
    }

    bool register_game_costume(Character character, uint16_t item_id, std::string name,
                               bool enabled = true);
    std::optional<uint16_t> register_mod_costume(Character character, std::string name,
                                                 std::string owner_mod, std::string model_bind_path,
                                                 CostumeConfig config = {});
    bool update_costume(uint16_t item_id, const CostumeConfig& config,
                        std::string model_bind_path = {});
    bool set_enabled(uint16_t item_id, bool enabled);
    void set_character_asset_profile(Character character, uint8_t profile);
    const CostumeRecord* find(uint16_t item_id) const;
    CostumeRecord* find(uint16_t item_id);
    bool is_active(uint16_t item_id) const;
    uint16_t resolve_equipped(Character character, uint16_t item_id) const;
    std::vector<uint16_t> active_costumes(Character character) const;

private:
    static constexpr size_t index(Character character) { return static_cast<size_t>(character) - 1; }
    std::map<uint16_t, CostumeRecord> records_;
    std::array<uint8_t, kCharactersPerSet> character_asset_profiles_{};
    std::array<uint16_t, kCharactersPerSet> game_default_ids_{};
};
}  // namespace nx::p5r::costumes
