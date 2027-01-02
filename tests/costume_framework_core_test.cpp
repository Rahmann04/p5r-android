#include "costume_framework_core.h"

#include <cassert>
#include <cstdint>
#include <string>

using namespace nx::p5r::costumes;

int main() {
    Registry registry;

    // Character enum and table order must match the PC framework (1..10).
    assert(Registry::item_id_for(0, Character::Joker) == 0x7010);
    assert(Registry::item_id_for(0, Character::Sumire) == 0x7019);
    assert(Registry::is_outfit_id(0x700D));
    assert(!Registry::is_outfit_id(0x8000));
    assert(Registry::is_mod_outfit_id(0x711E));
    assert(!Registry::is_mod_outfit_id(0x711D));

    CostumeConfig config;
    auto first = registry.register_mod_costume(Character::Joker, "Neon Suit", "PackA",
                                               "Joker/Neon Suit.gmd", config);
    assert(first && *first == 0x711E);
    assert(registry.is_active(*first));
    assert(registry.find(0x7010)->name == "Phantom Suit");
    assert(registry.find_game_costume(Character::Joker, "phantom suit") == 0x7010);
    assert(registry.find(0x7076)->name == "Trish Costume v1");
    assert(registry.find(0x701C)->enabled == false); // Morgana: winter uniform is disabled.
    assert(registry.find(0x7036)->enabled == false); // Akechi: summer clothes are disabled.
    assert(registry.find(0x70E1)->enabled == false); // Sumire: Starlight Outfit is disabled.
    assert(registry.find(*first)->name == "Neon Suit");
    assert(registry.find(*first)->model_bind_path == "Joker/Neon Suit.gmd");
    CostumeConfig overlay; overlay.has_name=true; overlay.name="Configured Suit"; overlay.is_default=true;
    assert(registry.apply_mod_metadata(*first,"PackB",overlay,"Joker/Configured.gmd","/mods/PackB/Configured.gmd","", "", {}, true, {}));
    assert(registry.find(*first)->model_bind_path=="Joker/Configured.gmd");
    assert(registry.find(*first)->model_file_path=="/mods/PackB/Configured.gmd");
    const auto resolved_model = registry.resolve_model(*first);
    assert(resolved_model);
    assert(resolved_model->virtual_path=="Joker/Configured.gmd");
    assert(resolved_model->host_path=="/mods/PackB/Configured.gmd");
    const auto model_binding = registry.resolve_model_binding("joker\\configured.gmd");
    assert(model_binding);
    assert(model_binding->character == Character::Joker);
    assert(model_binding->item_id == *first);
    assert(model_binding->host_path == "/mods/PackB/Configured.gmd");
    assert(!registry.resolve_model(0x7010)); // Built-in outfits have no mod-host model mapping.
    const std::map<std::string,std::string> named_assets{
        {"BATTLE_CUTIN.DDS","/mods/PackB/battle_cutin.dds"},
        {"Melee_Weapon.GMD","/mods/PackB/melee_weapon.gmd"}
    };
    assert(registry.apply_mod_metadata(*first,"PackB",overlay,"","", "/mods/PackB/description.msg",
                                       "", named_assets, true, {}));
    assert(registry.resolve_asset(*first,"BATTLE_CUTIN.DDS")=="/mods/PackB/battle_cutin.dds");
    assert(registry.resolve_asset(*first,"melee_weapon.gmd")=="/mods/PackB/melee_weapon.gmd");
    assert(!registry.resolve_asset(*first,"missing.dds"));
    assert(registry.resolve_description(*first)=="/mods/PackB/description.msg");
    assert(!registry.resolve_description(0x7010));
    assert(registry.find(*first)->name=="Configured Suit" && registry.find(*first)->config.is_default);
    const std::map<std::string,std::string> binds{{"MODEL/test.bin","/mods/PackB/bind/MODEL/test.bin"}};
    assert(registry.apply_mod_metadata(*first,"PackB",overlay,"","", "", "", {}, true, binds));
    assert(registry.find(*first)->bind_assets.at("model/test.bin")=="/mods/PackB/bind/MODEL/test.bin");
    registry.apply_global_bind_assets({{"MODEL/global.bin","/mods/PackA/bind/MODEL/global.bin"}});
    registry.apply_character_assets(Character::Joker, 1, {{"GUI/face.bin", "/mods/PackA/characters/Joker/1/gui/face.bin"},{"femulator/spd/face.spd", "/mods/PackA/characters/Joker/1/femulator/spd/face.spd"}});
    assert(registry.resolve_character_asset(Character::Joker, 1, "GUI\\face.bin") == "/mods/PackA/characters/Joker/1/gui/face.bin");
    assert(registry.resolve_character_asset(Character::Joker, 1, "FEMULATOR/SPD/face.spd") == "/mods/PackA/characters/Joker/1/femulator/spd/face.spd");
    registry.apply_character_assets(Character::Joker, 1, {{"GUI/face.bin", "/mods/PackB/characters/Joker/1/gui/face.bin"}});
    assert(registry.resolve_character_asset(Character::Joker, 1, "gui/face.bin") ==
           "/mods/PackB/characters/Joker/1/gui/face.bin"); // Later roots overlay earlier roots.

    assert(!registry.resolve_character_asset(Character::Joker, 2, "GUI/face.bin"));
    assert(!registry.resolve_character_asset(Character::Joker, 17, "GUI/face.bin"));
    assert(!registry.resolve_character_asset(Character::Joker, 1, "../outside.bin"));
    assert(registry.global_bind_assets().at("model/global.bin")=="/mods/PackA/bind/MODEL/global.bin");
    assert(registry.resolve_bind_asset(*first,"MODEL/test.bin")=="/mods/PackB/bind/MODEL/test.bin");
    assert(registry.resolve_bind_asset(*first,"model\\test.BIN")=="/mods/PackB/bind/MODEL/test.bin");
    assert(registry.resolve_bind_asset(*first,"MODEL/global.bin")=="/mods/PackA/bind/MODEL/global.bin");
    registry.apply_global_bind_assets({{"MODEL/test.bin","/mods/GlobalOverride/MODEL/test.bin"}});
    assert(registry.resolve_bind_asset(*first,"MODEL/test.bin")=="/mods/PackB/bind/MODEL/test.bin");
    assert(registry.resolve_bind_asset(0x7010,"MODEL/test.bin")=="/mods/GlobalOverride/MODEL/test.bin");
    assert(!registry.resolve_bind_asset(0x7010,"MODEL/../outside.bin"));
    assert(!registry.resolve_bind_asset(*first,"MODEL/missing.bin"));
    assert(registry.apply_mod_metadata(*first,"PackC",CostumeConfig{},"","", "", "", {}, false, {}));
    assert(registry.find(*first)->name=="Configured Suit" && registry.find(*first)->config.is_default);

    // Slot allocation is per character and does not collide across character entries.
    auto ryuji = registry.register_mod_costume(Character::Ryuji, "Street Gear", "PackA",
                                               "costumes/Ryuji/Street Gear.gmd", config);
    assert(ryuji && *ryuji == 0x711F);

    registry.set_character_asset_profile(Character::Joker, 2);
    assert(registry.character_asset_profile(Character::Joker) == 2);
    registry.set_character_asset_profile(Character::Joker, 17);
    assert(registry.character_asset_profile(Character::Joker) == 2);
    // Character asset profile mismatch makes the outfit inactive.
    assert(!registry.is_active(*first));
    assert(registry.resolve_equipped(Character::Joker, *first) == 0x7010);

    CostumeConfig profile_two;
    profile_two.character_assets = 2;
    auto second = registry.register_mod_costume(Character::Joker, "Night Suit", "PackB",
                                                "costumes/Joker/Night Suit.gmd", profile_two);
    assert(second && registry.is_active(*second));

    // Default costume wins over first-active fallback.
    CostumeConfig marked_default = profile_two;
    marked_default.is_default = true;
    auto preferred = registry.register_mod_costume(Character::Joker, "Preferred", "PackC",
                                                   "costumes/Joker/Preferred.gmd", marked_default);
    assert(preferred);
    assert(registry.resolve_equipped(Character::Joker, 0x7FFF) == *preferred);

    // Disabling the preferred mod returns to the first remaining active costume.
    assert(registry.set_enabled(*preferred, false));
    assert(registry.resolve_equipped(Character::Joker, 0x7FFF) == *second);

    // An active costume ID belonging to another character must not pass validation.
    assert(registry.resolve_equipped(Character::Joker, *ryuji) == *second);

    // Capacity is 256 additional sets for each character.
    Registry full;
    for (uint16_t i = 0; i < Registry::kModOutfitSets; ++i) {
        auto id = full.register_mod_costume(Character::Joker, "Costume", "CapacityTest",
                                            "costume.gmd");
        assert(id);
    }
    assert(!full.register_mod_costume(Character::Joker, "Overflow", "CapacityTest",
                                      "overflow.gmd"));
    assert(full.register_mod_costume(Character::Ann, "Independent", "CapacityTest",
                                     "ann.gmd"));

    return 0;
}
