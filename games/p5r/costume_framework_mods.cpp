#include "costume_framework_mods.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <system_error>

namespace nx::p5r::costumes {
namespace fs = std::filesystem;
namespace {

struct CharacterFolder {
    const char* name;
    Character character;
};

constexpr std::array<CharacterFolder, 10> kCharacters{{
    {"Joker", Character::Joker}, {"Ryuji", Character::Ryuji},
    {"Morgana", Character::Morgana}, {"Ann", Character::Ann},
    {"Yusuke", Character::Yusuke}, {"Makoto", Character::Makoto},
    {"Haru", Character::Haru}, {"Futaba", Character::Futaba},
    {"Akechi", Character::Akechi}, {"Sumire", Character::Sumire}
}};

std::string lower_ascii(std::string value) {
    for (char& c : value)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
}

bool has_gmd_extension(const fs::path& path) {
    return lower_ascii(path.extension().string()) == ".gmd";
}

bool safe_regular_file(const fs::path& path) {
    std::error_code ec;
    const auto status = fs::symlink_status(path, ec);
    return !ec && fs::is_regular_file(status) && !fs::is_symlink(status);
}

bool safe_directory(const fs::path& path) {
    std::error_code ec;
    const auto status = fs::symlink_status(path, ec);
    return !ec && fs::is_directory(status) && !fs::is_symlink(status);
}

std::string utf8_name(const fs::path& path) {
    const auto value = path.filename().u8string();
    return std::string(value.begin(), value.end());
}

void scan_character(const fs::path& character_root, const fs::path& costume_root,
                    const std::string& owner, Character character, ModScanResult& result) {
    std::error_code ec;
    fs::directory_iterator it(character_root, ec), end;
    if (ec) {
        result.warnings.push_back("Cannot enumerate character folder: " + character_root.string());
        return;
    }

    for (; it != end; it.increment(ec)) {
        if (ec) {
            result.warnings.push_back("Directory enumeration stopped: " + character_root.string());
            break;
        }
        const fs::directory_entry& entry = *it;
        const fs::path path = entry.path();

        if (safe_regular_file(path) && has_gmd_extension(path)) {
            ModEntry candidate;
            candidate.character = character;
            candidate.kind = ModEntryKind::NewOutfit;
            candidate.owner_mod = owner;
            candidate.display_name = path.stem().string();
            candidate.costume_root = costume_root;
            candidate.model_file = path;
            const fs::path bind = character_root / path.stem() / "bind";
            if (safe_directory(bind)) candidate.bind_root = bind;
            result.entries.push_back(std::move(candidate));
            continue;
        }

        if (!safe_directory(path)) continue;
        const fs::path model = path / "costume.gmd";
        if (!safe_regular_file(model) || !has_gmd_extension(model)) continue;

        ModEntry candidate;
        candidate.character = character;
        candidate.kind = ModEntryKind::ExistingOutfitReplacement;
        candidate.owner_mod = owner;
        candidate.display_name = utf8_name(path);
        candidate.costume_root = costume_root;
        candidate.model_file = model;
        const fs::path bind = path / "bind";
        if (safe_directory(bind)) candidate.bind_root = bind;
        result.entries.push_back(std::move(candidate));
    }
}

} // namespace

ModScanResult discover_mod_entries(const std::vector<fs::path>& roots) {
    ModScanResult result;
    for (const fs::path& root : roots) {
        const fs::path costumes = root / "costumes";
        if (!safe_directory(costumes)) continue;

        std::error_code ec;
        fs::directory_iterator it(costumes, ec), end;
        if (ec) {
            result.warnings.push_back("Cannot enumerate costumes directory: " + costumes.string());
            continue;
        }

        const std::string owner = root.parent_path().filename().string();
        for (; it != end; it.increment(ec)) {
            if (ec) {
                result.warnings.push_back("Directory enumeration stopped: " + costumes.string());
                break;
            }
            if (!safe_directory(it->path())) continue;

            const std::string folder = lower_ascii(utf8_name(it->path()));
            const auto character = std::find_if(kCharacters.begin(), kCharacters.end(),
                [&](const CharacterFolder& item) {
                    return folder == lower_ascii(item.name);
                });
            if (character == kCharacters.end()) continue;

            scan_character(it->path(), costumes, owner, character->character, result);
        }
    }

    // Stable order is important: the caller can apply the PC factory's first-free-slot
    // allocation deterministically, with later roots representing higher mod priority.
    std::stable_sort(result.entries.begin(), result.entries.end(),
        [](const ModEntry& a, const ModEntry& b) {
            if (a.owner_mod != b.owner_mod) return a.owner_mod < b.owner_mod;
            if (a.character != b.character)
                return static_cast<uint8_t>(a.character) < static_cast<uint8_t>(b.character);
            return a.model_file.generic_string() < b.model_file.generic_string();
        });
    return result;
}

} // namespace nx::p5r::costumes
