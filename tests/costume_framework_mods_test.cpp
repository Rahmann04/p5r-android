#include "costume_framework_mods.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace nx::p5r::costumes;

static void touch(const fs::path& path) {
    fs::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream << "test";
}

int main() {
    const fs::path base = fs::temp_directory_path() / "p5r_costume_discovery_test";
    std::error_code ec;
    fs::remove_all(base, ec);

    const fs::path low = base / "mods" / "LowPack" / "romfs";
    const fs::path high = base / "mods" / "HighPack" / "romfs";
    touch(low / "costumes" / "joker" / "Blue Suit.GMD");
    touch(low / "costumes" / "Ann" / "Red Dress" / "costume.gmd");
    touch(high / "costumes" / "Joker" / "Gold Suit.gmd");
    touch(high / "costumes" / "Ryuji" / "Invalid.txt");

    const ModScanResult result = discover_mod_entries({low, high});
    assert(result.entries.size() == 3);
    assert(result.entries[0].owner_mod == "LowPack");
    bool saw_new_joker = false;
    bool saw_existing_ann = false;
    bool saw_high_joker = false;
    for (const auto& entry : result.entries) {
        if (entry.owner_mod == "LowPack" && entry.character == Character::Joker &&
            entry.kind == ModEntryKind::NewOutfit && entry.display_name == "Blue Suit")
            saw_new_joker = true;
        if (entry.owner_mod == "LowPack" && entry.character == Character::Ann &&
            entry.kind == ModEntryKind::ExistingOutfitReplacement)
            saw_existing_ann = true;
        if (entry.owner_mod == "HighPack" && entry.character == Character::Joker &&
            entry.display_name == "Gold Suit")
            saw_high_joker = true;
    }
    assert(saw_new_joker && saw_existing_ann && saw_high_joker);

    fs::remove_all(base, ec);
    return 0;
}
