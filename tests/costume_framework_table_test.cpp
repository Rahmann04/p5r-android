#include "costume_framework_table.h"
#include "costume_framework_core.h"
#include <cassert>
using namespace nx::p5r::costumes;

int main() {
    static_assert(kVirtualOutfitEntryCount == 2846);
    static_assert(kVirtualOutfitReservedEntries + kVirtualOutfitGameEntries == 286);
    const auto entries = build_virtual_outfit_entries();
    assert(entries.size() == 2846);
    assert(entries[13].equippable_flags == 2);
    assert(entries[13].unknown11 == 0x0104);
    assert(entries[0].unknown2 == 0xFFFF && entries[0].equippable_flags == 0xFFFF);
    assert(entries[15].unknown11 == 0x0104);
    assert(entries[16].equippable_flags == 512);
    assert(entries[25].equippable_flags == 4);
    assert(entries[286].equippable_flags == 512); // First mod outfit set, Joker.
    assert(entries[287].equippable_flags == 1024); // First mod outfit set, Ryuji.
    assert(entries[2845].equippable_flags == 4);

    Registry registry;
    const auto mod_id = registry.register_mod_costume(Character::Joker, "Test Outfit", "TestMod", "Joker/test.gmd");
    assert(mod_id && *mod_id == Registry::kFirstModOutfit);
    const auto live_entries = build_virtual_outfit_entries(registry);
    assert(live_entries[16].equippable_flags == 512); // Active built-in Joker outfit.
    assert(live_entries[26].equippable_flags == 0); // Disabled built-in Morgana outfit.
    assert(live_entries[286].equippable_flags == 512); // Registered Joker mod outfit.
    assert(live_entries[287].equippable_flags == 0); // Unregistered Ryuji slot stays hidden.
    assert(live_entries[2845].equippable_flags == 0); // Unused final virtual slot stays hidden.
    assert(Registry::kFirstModOutfit == 0x711E);
    assert(virtual_outfit_section_size_be() == 0xC0630100u); // 2846 * 32, big-endian byte order.
    return 0;
}
