#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nx::p5r::costumes {

// Native, endian-explicit data model for the PC framework's VirtualOutfitsSection.
// The builder supplies the guarded post-parse ITEM.TBL expansion hook in game.cpp.
// Its output is host-endian because the native parser has already byte-swapped the loaded section.
struct VirtualOutfitEntry {
    uint32_t icon = 4;
    uint16_t unknown0 = 0;
    uint16_t unknown1 = 0;
    uint16_t unknown2 = 0;
    uint16_t equippable_flags = 0;
    uint16_t unknown3 = 0;
    uint16_t unknown4 = 0;
    uint16_t unknown5 = 0;
    uint16_t unknown6 = 0;
    uint16_t unknown7 = 0;
    uint16_t unknown8 = 0x6400;
    uint16_t unknown9 = 0;
    uint16_t unknown10 = 0x1400;
    uint16_t unknown11 = 0;
    uint16_t unknown12 = 0;
};
static_assert(sizeof(VirtualOutfitEntry) == 32);

inline constexpr size_t kVirtualOutfitEntryCount = (27 + 256) * 10 + 16;
inline constexpr size_t kVirtualOutfitReservedEntries = 16;
inline constexpr size_t kVirtualOutfitGameEntries = 27 * 10;

std::vector<VirtualOutfitEntry> build_virtual_outfit_entries();
// Build ITEM.TBL rows from the active registry so empty/disabled virtual slots are not exposed.
std::vector<VirtualOutfitEntry> build_virtual_outfit_entries(const Registry& registry);
uint32_t virtual_outfit_section_size_be();

} // namespace nx::p5r::costumes
