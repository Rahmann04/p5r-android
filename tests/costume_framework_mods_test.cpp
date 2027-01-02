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
    assert(result.entries[0].kind == ModEntryKind::NewOutfit);
    assert(result.entries[0].character == Character::Joker);
    assert(result.entries[0].display_name == "Blue Suit");
    assert(result.entries[1].kind == ModEntryKind::ExistingOutfitReplacement);
    assert(result.entries[1].character == Character::Ann);
    assert(result.entries[2].owner_mod == "HighPack");
    assert(result.entries[2].display_name == "Gold Suit");

    fs::remove_all(base, ec);
    return 0;
}
