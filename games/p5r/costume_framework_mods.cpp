#include "costume_framework_mods.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <iterator>
#include <system_error>
#include <utility>

namespace nx::p5r::costumes {
namespace fs = std::filesystem;
namespace {
struct CharacterFolder { const char* name; Character character; };
constexpr std::array<CharacterFolder, 10> kCharacters{{
    {"Joker", Character::Joker}, {"Ryuji", Character::Ryuji},
    {"Morgana", Character::Morgana}, {"Ann", Character::Ann},
    {"Yusuke", Character::Yusuke}, {"Makoto", Character::Makoto},
    {"Haru", Character::Haru}, {"Futaba", Character::Futaba},
    {"Akechi", Character::Akechi}, {"Sumire", Character::Sumire}
}};
std::string lower_ascii(std::string value) {
    for (char& c : value) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
bool has_gmd_extension(const fs::path& path) { return lower_ascii(path.extension().string()) == ".gmd"; }
bool safe_regular_file(const fs::path& path) {
    std::error_code ec; const auto status = fs::symlink_status(path, ec);
    return !ec && fs::is_regular_file(status) && !fs::is_symlink(status);
}
bool safe_directory(const fs::path& path) {
    std::error_code ec; const auto status = fs::symlink_status(path, ec);
    return !ec && fs::is_directory(status) && !fs::is_symlink(status);
}
std::string utf8_name(const fs::path& path) {
    const auto value = path.filename().u8string();
    return std::string(value.begin(), value.end());
}
void scan_character(const fs::path& character_root, const fs::path& costume_root,
                    const std::string& owner, Character character, ModScanResult& result) {
    std::vector<ModEntry> discovered;
    std::error_code ec;
    fs::directory_iterator it(character_root, ec), end;
    if (ec) { result.warnings.push_back("Cannot enumerate character folder: " + character_root.string()); return; }
    for (; it != end; it.increment(ec)) {
        if (ec) { result.warnings.push_back("Directory enumeration stopped: " + character_root.string()); break; }
        const fs::path path = it->path();
        if (safe_regular_file(path) && has_gmd_extension(path)) {
            ModEntry item; item.character = character; item.kind = ModEntryKind::NewOutfit;
            item.owner_mod = owner; item.display_name = path.stem().string();
            item.costume_root = costume_root; item.model_file = path;
            discovered.push_back(std::move(item)); continue;
        }
        if (!safe_directory(path)) continue;
        const fs::path model = path / "costume.gmd";
        if (!safe_regular_file(model)) continue;
        ModEntry item; item.character = character; item.kind = ModEntryKind::ExistingOutfitReplacement;
        item.owner_mod = owner; item.display_name = utf8_name(path);
        item.costume_root = costume_root; item.model_file = model;
        const fs::path bind = path / "bind";
        if (safe_directory(bind)) item.bind_root = bind;
        discovered.push_back(std::move(item));
    }
    std::sort(discovered.begin(), discovered.end(), [](const ModEntry& a, const ModEntry& b) {
        return a.model_file.generic_string() < b.model_file.generic_string();
    });
    result.entries.insert(result.entries.end(), std::make_move_iterator(discovered.begin()),
                          std::make_move_iterator(discovered.end()));
}
} // namespace

ModScanResult discover_mod_entries(const std::vector<fs::path>& roots) {
    ModScanResult result;
    for (const fs::path& root : roots) {
        ModSource source;
        source.mod_root = root; source.owner_mod = root.parent_path().filename().string();
        source.costumes_root = root / "costumes"; source.bind_root = root / "bind";
        source.has_costumes = safe_directory(source.costumes_root);
        source.has_bind = safe_directory(source.bind_root);
        // Preserve bind-only sources; the old scanner discarded them.
        if (!source.has_costumes && !source.has_bind) continue;
        result.sources.push_back(source);
        if (!source.has_costumes) continue;

        std::error_code ec;
        fs::directory_iterator it(source.costumes_root, ec), end;
        if (ec) { result.warnings.push_back("Cannot enumerate costumes directory: " + source.costumes_root.string()); continue; }
        for (; it != end; it.increment(ec)) {
            if (ec) { result.warnings.push_back("Directory enumeration stopped: " + source.costumes_root.string()); break; }
            if (!safe_directory(it->path())) continue;
            const std::string folder = lower_ascii(utf8_name(it->path()));
            const auto character = std::find_if(kCharacters.begin(), kCharacters.end(),
                [&](const CharacterFolder& item) { return folder == lower_ascii(item.name); });
            if (character != kCharacters.end())
                scan_character(it->path(), source.costumes_root, source.owner_mod, character->character, result);
        }
    }
    // Source and candidate ordering preserve LayeredFS priority (low to high).
    return result;
}
} // namespace nx::p5r::costumes
