#include "costume_framework_table.h"
#include "costume_framework_core.h"

namespace nx::p5r::costumes {
namespace {
constexpr std::array<uint16_t, 10> kOrderedEquippable{
    512, 1024, 2048, 4096, 8192, 16384, 32768, 1, 2, 4
};
constexpr uint32_t to_be32(uint32_t value) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return value;
#else
    return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8) |
           ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
#endif
}
}

std::vector<VirtualOutfitEntry> build_virtual_outfit_entries() {
    std::vector<VirtualOutfitEntry> entries(kVirtualOutfitEntryCount);
    for (size_t i = 0; i < entries.size(); ++i) {
        auto& entry = entries[i];
        if (i == 13) {
            entry.equippable_flags = 2; // Akechi reserved Dark Suit slot.
            entry.unknown11 = 0x0104;
        } else if (i < kVirtualOutfitReservedEntries) {
            entry.unknown2 = 0xFFFF;
            entry.equippable_flags = 0xFFFF;
            entry.unknown11 = 0x0104;
        } else {
            entry.equippable_flags = kOrderedEquippable[(i - kVirtualOutfitReservedEntries) % 10];
            entry.unknown11 = 0x1F03;
        }
    }
    return entries;
}

std::vector<VirtualOutfitEntry> build_virtual_outfit_entries(const Registry& registry) {
    auto entries = build_virtual_outfit_entries();
    for (size_t i = kVirtualOutfitReservedEntries; i < entries.size(); ++i) {
        const size_t outfit_index = i - kVirtualOutfitReservedEntries;
        const uint16_t set = static_cast<uint16_t>(outfit_index / Registry::kCharactersPerSet);
        const auto character = static_cast<Character>(
            outfit_index % Registry::kCharactersPerSet + 1);
        const uint16_t item_id = Registry::item_id_for(set, character);
        // ITEM.TBL's equippable mask is the character bit. Keep it only when the
        // corresponding built-in or registered mod costume is actually available.
        entries[i].equippable_flags = registry.is_active(item_id)
            ? kOrderedEquippable[static_cast<size_t>(character) - 1]
            : 0;
    }
    return entries;
}

uint32_t virtual_outfit_section_size_be() {
    return to_be32(static_cast<uint32_t>(kVirtualOutfitEntryCount * sizeof(VirtualOutfitEntry)));
}

} // namespace nx::p5r::costumes
