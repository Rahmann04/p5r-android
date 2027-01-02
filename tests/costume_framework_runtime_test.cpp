#include "costume_framework_runtime.h"
#include <nx/runtime.h>

#include <cassert>
#include <cstdarg>
#include <filesystem>
#include <fstream>
#include <memory>
#include <system_error>

namespace nx {
void log(const char*, ...) {}
}

using namespace nx::p5r::costumes;
namespace fs = std::filesystem;

static void touch(const fs::path& path) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << "gmd";
}

int main() {
    const fs::path base = fs::temp_directory_path() / "p5r_costume_runtime_snapshot_test";
    std::error_code ec;
    fs::remove_all(base, ec);
    const fs::path root = base / "mods" / "SnapshotPack" / "romfs";
    const fs::path model = root / "costumes" / "Joker" / "Snapshot Suit.gmd";
    touch(model);
    const fs::path morgana_model = root / "costumes" / "Morgana" / "Morgana Mod Suit.gmd";
    touch(morgana_model);
    const fs::path costume_folder = model.parent_path() / model.stem();
    const fs::path config = costume_folder / "config.yaml";
    const fs::path cutin_asset = costume_folder / "battle_cutin.dds";
    touch(cutin_asset);
    const fs::path weapon_asset = costume_folder / "melee_weapon.gmd";
    touch(weapon_asset);
    const fs::path global_bind = root / "bind" / "Content" / "shared.bin";
    touch(global_bind);
    const fs::path global_only_bind = root / "bind" / "Content" / "global-only.bin";
    touch(global_only_bind);
    const fs::path local_bind = model.parent_path() / "Snapshot Suit" / "bind" / "Content" / "shared.bin";
    touch(local_bind);
    const fs::path high_root = base / "mods" / "HighPriority" / "romfs";
    const fs::path high_global_bind = high_root / "bind" / "Content" / "shared.bin";
    touch(high_global_bind);
    const fs::path character_asset = root / "characters" / "Joker" / "1" / "gui" / "face.bin";
    fs::create_directories(character_asset.parent_path());
    { std::ofstream out(character_asset, std::ios::binary); out << "gui"; }
    const fs::path conflicting_character_asset = root / "characters" / "Ann" / "1" / "gui" / "face.bin";
    fs::create_directories(conflicting_character_asset.parent_path());
    { std::ofstream out(conflicting_character_asset, std::ios::binary); out << "ann-gui"; }
    { std::ofstream out(config); out << "character_assets: slot_1\n"; }

    initialize_from_mod_roots({root, high_root});
    const std::shared_ptr<const Registry> first = runtime_registry();
    assert(first);
    const auto first_id = first->find_game_costume(Character::Joker, "Phantom Suit");
    assert(first_id);
    const auto mod_model = first->resolve_model(0x711E);
    assert(mod_model && mod_model->virtual_path == "Joker/Snapshot Suit.gmd");
    assert(mod_model->host_path == model.string());
    assert(resolve_model(0x711E));
    assert(resolve_costume_item_from_model_request(static_cast<Character>(0), 177) == 0);
    assert(first->resolve_model_file("Joker/Snapshot Suit.gmd") == model.string());
    assert(!first->resolve_model_file("Joker/unknown.gmd"));
    assert(first->resolve_model_file("joker\\SNAPSHOT SUIT.GMD") == model.string());
    const auto equipped_model = resolve_equipped_model(Character::Joker, 0x711E);
    assert(equipped_model && equipped_model->virtual_path == "Joker/Snapshot Suit.gmd");
    assert(equipped_model->host_path == model.string());
    const auto fallback_model = resolve_equipped_model(Character::Joker, 0x7FFF);
    assert(fallback_model && fallback_model->virtual_path == "Joker/Snapshot Suit.gmd");
    assert(!resolve_equipped_model(static_cast<Character>(0), 0x711E));
    assert(!resolve_equipped_asset(static_cast<Character>(0), 0x711E, "battle_cutin.dds"));
    // Per-costume bind payloads override global binds; later (higher-priority) roots win globally.
    assert(resolve_bind_asset(0x711E, "CONTENT/shared.bin") == local_bind.string());
    assert(resolve_global_bind_asset("content/SHARED.bin") == high_global_bind.string());
    assert(resolve_bind_asset(0x711E, "CONTENT/global-only.bin") == global_only_bind.string());
    assert(!resolve_global_bind_asset("../escape.bin"));
    assert(resolve_character_asset(Character::Joker, 1, "GUI/face.bin") == character_asset.string());
    assert(!resolve_character_asset(Character::Joker, 2, "GUI/face.bin"));
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x7010);
    assert(resolve_item_name(0x711E) == std::string("Snapshot Suit"));
    assert(!resolve_item_name(0x7010)); // preserve original game NAME.TBL text
    assert(resolve_item_name(0x711F) == std::string("UNUSED (Equipping will break game!)"));
    assert(Registry::is_outfit_id(0x7FFF));
    assert(!Registry::is_virtual_outfit_entry_id(0x7FFF));
    assert(resolve_item_name(0x7FFF) == std::string("UNUSED (Equipping will break game!)"));
    assert(resolve_item_count(0x7FFF, 99) == 0);
    assert(!should_write_item_count(0x7FFF));
    assert(resolve_item_count(0x711E, 0) == 0); // character asset profile 1 is not selected yet
    assert(resolve_item_count(0x711F, 99) == 0);
    assert(resolve_item_count(0x7010, 0, true) == 1);
    assert(resolve_item_count(0x1000, 7) == 7);
    assert(!should_write_item_count(0x711E));
    assert(should_write_item_count(0x1000));
    assert(normalize_loaded_equipped_costume(Character::Joker, 0x7FFF) == 0x7010);
    assert(set_equipped_costume(Character::Joker, 0x7FFF) == 0x7010);
    assert(observed_equipped_costume(Character::Joker) == 0x7010);
    // The native model-path hook publishes the owner found from the generated path,
    // not from an assumed packed formatter field.
    const auto observed_binding = resolve_runtime_model_binding("Joker/Snapshot Suit.gmd");
    assert(observed_binding);
    publish_equipped_costume(observed_binding->character, observed_binding->item_id);
    assert(observed_equipped_costume(Character::Joker) == 0x711E);
    assert(resolve_runtime_asset("CONTENT/shared.bin") == local_bind.string());
    assert(observed_equipped_costume(Character::Joker) == 0x7010);
    assert(resolve_gap_outfit_item_id(Character::Joker, 0x711E) == 0x7146);
    assert(resolve_gap_outfit_item_id(Character::Joker, 0x711E) == 0x7146);
    assert(resolve_gap_outfit_item_id(Character::Morgana, 0x711E) == 0);
    assert(resolve_emt_gap_model_id(Character::Joker, 48) == 48);
    assert(resolve_emt_gap_model_id(Character::Morgana, 48) == 48);
    assert(set_character_asset_profile(Character::Joker, 1));
    assert(resolve_costume_item_from_model_request(Character::Joker, 177) == 0x711E);
    assert(resolve_costume_item_from_model_request(Character::Morgana, 177) == 0x7120);
    publish_equipped_costume(Character::Morgana, 0x7120);
    assert(resolve_gap_model_id(Character::Morgana, 48) == 51);
    publish_equipped_costume(Character::Joker, 0x711E);
    assert(resolve_gap_model_id(Character::Joker, 48) == 181);
    const auto live_binding = resolve_runtime_model_binding("JOKER/SNAPSHOT SUIT.GMD");
    assert(live_binding);
    assert(live_binding->character == Character::Joker);
    assert(live_binding->item_id == 0x711E);
    assert(live_binding->host_path == model.string());
    assert(!resolve_runtime_model_binding("Joker/unknown.gmd"));
    assert(resolve_item_count(0x711E, 0) == 1);
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x711E);
    const auto weapon_binding = resolve_equipped_asset_binding(Character::Joker, 0x711E, "melee_weapon.gmd");
    assert(weapon_binding);
    assert(weapon_binding->virtual_path == "Joker/Snapshot Suit/melee_weapon.gmd");
    assert(weapon_binding->host_path == weapon_asset.string());
    assert(resolve_runtime_asset(weapon_binding->virtual_path) == weapon_asset.string());
    const auto cutin_binding = resolve_equipped_asset_binding(Character::Joker, 0x711E, "battle_cutin.dds");
    assert(cutin_binding && cutin_binding->virtual_path == "Joker/Snapshot Suit/battle_cutin.dds");
    assert(cutin_binding->host_path == cutin_asset.string());
    assert(resolve_costume_runtime_asset(Character::Joker, 0x711E, "Joker/Snapshot Suit/battle_cutin.dds") == cutin_asset.string());
    assert(selected_character_asset_profile(Character::Joker) == 1);
    assert(resolve_character_asset(Character::Joker, "GUI/face.bin") == character_asset.string());
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x711E);
    assert(resolve_runtime_asset("GUI/face.bin") == character_asset.string());
    assert(resolve_runtime_asset("CONTENT/shared.bin") == local_bind.string());
    publish_equipped_costume(Character::Joker, 0x711E);
    assert(observed_equipped_costume(Character::Joker) == 0x711E);
    // Every publisher enforces the same PC-style valid equipped-ID invariant.
    publish_equipped_costume(Character::Joker, 0x7FFF);
    assert(observed_equipped_costume(Character::Joker) == 0x711E);
    publish_equipped_costume(Character::Joker, 0x711F); // Ryuji's slot cannot become Joker's equipped costume.
    assert(observed_equipped_costume(Character::Joker) == 0x711E);
    assert(resolve_runtime_asset("CONTENT/shared.bin") == local_bind.string());
    // The explicit-character adapter follows PC AddBind ordering: a costume-local
    // bind wins over the global bind, then the selected character profile is consulted.
    assert(resolve_costume_runtime_asset(Character::Joker, 0x711E, "CONTENT/shared.bin") == local_bind.string());
    assert(first->resolve_costume_bind_asset(0x711E, "CONTENT/shared.bin") == local_bind.string());
    assert(!first->resolve_costume_bind_asset(0x711E, "CONTENT/global-only.bin"));
    assert(resolve_costume_runtime_asset(Character::Joker, 0x711E, "CONTENT/global-only.bin") == global_only_bind.string());
    assert(resolve_costume_runtime_asset(Character::Joker, 0x711E, "GUI/face.bin") == character_asset.string());
    // Invalid/disabled costume IDs are normalized through the PC-style valid-ID fallback.
    assert(resolve_costume_runtime_asset(Character::Joker, 0x7FFF, "CONTENT/shared.bin") == local_bind.string());
    assert(!resolve_costume_runtime_asset(static_cast<Character>(0), 0x711E, "CONTENT/shared.bin"));
    // A shared virtual path claimed by two selected character profiles is ambiguous.
    assert(set_character_asset_profile(Character::Ann, 1));
    assert(!resolve_runtime_asset("GUI/face.bin"));
    assert(set_character_asset_profile(Character::Ann, 0));
    assert(resolve_runtime_asset("GUI/face.bin") == character_asset.string());
    assert(!set_character_asset_profile(Character::Joker, 17));

    // Rebuilding publishes a new registry but must not invalidate readers
    // that still hold the previous snapshot.
    fs::remove(model, ec);
    initialize_from_mod_roots({root});
    const std::shared_ptr<const Registry> second = runtime_registry();
    assert(second && second.get() != first.get());
    assert(!second->find(0x711E));
    assert(!resolve_model(0x711E));
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x7010);
    assert(first->resolve_model(0x711E));
    // Restore the mod payload before verifying profile persistence across a rescan.
    touch(model);
    // The chosen per-character profile remains active when the registry is rebuilt.
    initialize_from_mod_roots({root});
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x711E);
    assert(set_character_asset_profile(Character::Joker, 0));
    assert(resolve_equipped(Character::Joker, 0x7FFF) == 0x7010); // Retained snapshot remains valid after publication.
    fs::remove_all(base, ec);
    return 0;
}
