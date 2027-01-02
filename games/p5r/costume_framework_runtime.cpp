#include "costume_framework_runtime.h"
#include "costume_framework_mods.h"
#include <nx/runtime.h>

#include <atomic>
#include <array>
#include <charconv>
#include <mutex>
#include <string>
#include <utility>
#include <map>
#include <set>
#include <cctype>
#if defined(__ANDROID__)
#include "platform.h"
#endif

namespace nx::p5r::costumes {
namespace {
std::mutex& registry_update_mutex() {
    static std::mutex mutex;
    return mutex;
}
struct GapOutfitState {
    uint16_t original_id = 0;
    uint16_t mapped_id = 0;
};
std::array<GapOutfitState, Registry::kCharactersPerSet>& gap_outfit_states() {
    static std::array<GapOutfitState, Registry::kCharactersPerSet> states{};
    return states;
}
std::array<std::atomic<uint16_t>, Registry::kCharactersPerSet>& observed_equipped_costumes() {
    static std::array<std::atomic<uint16_t>, Registry::kCharactersPerSet> ids{};
    return ids;
}
std::array<uint8_t, Registry::kCharactersPerSet>& selected_asset_profiles() {
    static std::array<uint8_t, Registry::kCharactersPerSet> profiles{};
    return profiles;
}
std::atomic<std::shared_ptr<const Registry>>& registry_snapshot() {
    static std::atomic<std::shared_ptr<const Registry>> snapshot{std::make_shared<Registry>()};
    return snapshot;
}
}

std::shared_ptr<const Registry> runtime_registry() {
    return registry_snapshot().load(std::memory_order_acquire);
}

void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots) {
    // Build off to the side. Game readers keep using the previous immutable snapshot
    // until the complete replacement is ready, so a rescan cannot expose a half-built
    // registry or invalidate references held by another thread.
    Registry registry;
    const ModScanResult scan = discover_mod_entries(roots);
    size_t costume_sources = 0, bind_sources = 0;
    size_t registered_new = 0, applied_overrides = 0, unmatched_overrides = 0, failed = 0, global_bind_files = 0;

    for (const ModSource& source : scan.sources) {
        costume_sources += source.has_costumes ? 1 : 0;
        bind_sources += source.has_bind ? 1 : 0;
        std::map<std::string,std::string> global_binds;
        for (const auto& [virtual_path, host_path] : source.global_bind_assets)
            global_binds.insert_or_assign(virtual_path, host_path.string());
        global_bind_files += global_binds.size();
        registry.apply_global_bind_assets(global_binds);
        for (const auto& [slot, files] : source.character_assets) {
            std::map<std::string,std::string> assets;
            for (const auto& [virtual_path, host_path] : files) assets.emplace(virtual_path, host_path.string());
            registry.apply_character_assets(static_cast<Character>(slot.first), slot.second, assets);
        }
        nx::log("p5r costume framework: source=%s costumes=%s bind=%s",
                source.owner_mod.c_str(), source.has_costumes ? "yes" : "no",
                source.has_bind ? "yes" : "no");
    }

    // Build one CRI-visible overlay from the PC framework's loose AddBind files.
    // The archive path is the same relative path that the model/weapon hooks return.
    std::map<std::string, std::pair<std::string, std::string>> cpk_files;
    auto canonical_cpk_key = [](std::string path) {
        for (char& ch : path) {
            if (ch == '\\') ch = '/';
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (path.empty() || path.front() == '/' || path.find(':') != std::string::npos)
            return std::string{};
        size_t begin = 0;
        while (begin <= path.size()) {
            const size_t end = path.find('/', begin);
            const std::string part = path.substr(begin, end == std::string::npos ? path.size() - begin : end - begin);
            if (part.empty() || part == "." || part == "..") return std::string{};
            if (end == std::string::npos) break;
            begin = end + 1;
        }
        return path;
    };
    auto add_cpk_file = [&](const std::string& virtual_path, const std::filesystem::path& host_path) {
        const std::string key = canonical_cpk_key(virtual_path);
        if (!key.empty() && !host_path.empty())
            cpk_files.insert_or_assign(key, std::make_pair(virtual_path, host_path.string()));
    };

    // Global binds override profile payloads. Source order is low-to-high priority.
    for (const ModSource& source : scan.sources)
        for (const auto& [virtual_path, host_path] : source.global_bind_assets)
            add_cpk_file(virtual_path, host_path);

    // Mod roots are ordered from lower to higher priority by LayeredFS.
    // Applying entries in scan order preserves that precedence for shared assets.
    for (const ModEntry& entry : scan.entries) {
        std::map<std::string, std::string> assets;
        std::map<std::string, std::string> asset_bind_paths;
        // PC resolver precedence: costume-local binds first, then named optional
        // payloads. The later insert_or_assign operations implement that order.
        for (const auto& [virtual_path, host_path] : entry.bind_assets)
            add_cpk_file(virtual_path, host_path);
        for (const auto& [name, path] : entry.assets) {
            assets.emplace(name, path.string());
            const std::string virtual_path = path.lexically_relative(entry.costume_root).generic_string();
            if (!virtual_path.empty() && !virtual_path.starts_with("../")) {
                asset_bind_paths.emplace(name, virtual_path);
                add_cpk_file(virtual_path, path);
            }
        }
        if (!entry.model_file.empty()) {
            const std::string model_virtual_path =
                entry.model_file.lexically_relative(entry.costume_root).generic_string();
            if (!model_virtual_path.empty() && !model_virtual_path.starts_with("../"))
                add_cpk_file(model_virtual_path, entry.model_file);
        }
        const std::string model_file = entry.model_file.empty() ? std::string{} : entry.model_file.string();
        const std::string model_bind = entry.model_file.empty() ? std::string{} : entry.model_file.lexically_relative(entry.costume_root).generic_string();
        const std::string description = entry.description_file.empty() ? std::string{} : entry.description_file.string();
        const std::string bind = entry.bind_root.empty() ? std::string{} : entry.bind_root.string();
        std::map<std::string,std::string> bind_assets;
        for (const auto& [virtual_path, host_path] : entry.bind_assets)
            bind_assets.emplace(virtual_path, host_path.string());

        if (entry.kind == ModEntryKind::NewOutfit) {
            if (model_file.empty() || model_bind.empty() || model_bind.starts_with("../")) { ++failed; continue; }
            const auto id = registry.register_mod_costume(entry.character, entry.display_name,
                                                           entry.owner_mod, model_bind, entry.config);
            if (!id || !registry.apply_mod_metadata(*id, entry.owner_mod, entry.config,
                                                     model_bind, model_file, description, bind, assets, entry.config_valid, bind_assets, asset_bind_paths)) {
                ++failed;
                continue;
            }
            ++registered_new;
            continue;
        }

        const auto id = registry.find_game_costume(entry.character, entry.display_name);
        if (!id) { ++unmatched_overrides; continue; }
        if (!registry.apply_mod_metadata(*id, entry.owner_mod, entry.config,
                                         model_bind, model_file, description, bind, assets,
                                         entry.config_valid, bind_assets, asset_bind_paths)) {
            ++failed;
            continue;
        }
        ++applied_overrides;
    }

    nx::log("p5r costume framework: roots=%zu sources=%zu costume_sources=%zu bind_sources=%zu "
            "registered_new=%zu applied_builtin_overrides=%zu unmatched_overrides=%zu global_bind_files=%zu failed=%zu",
            roots.size(), scan.sources.size(), costume_sources, bind_sources,
            registered_new, applied_overrides, unmatched_overrides, global_bind_files, failed);
    for (const std::string& warning : scan.warnings)
        nx::log("p5r costume framework: %s", warning.c_str());
    {
        std::lock_guard lock(registry_update_mutex());
#if defined(__ANDROID__)
        static constexpr std::array<const char*, Registry::kCharactersPerSet> character_names{{
            "JOKER", "RYUJI", "MORGANA", "ANN", "YUSUKE", "MAKOTO", "HARU", "FUTABA", "AKECHI", "SUMIRE"
        }};
        for (uint8_t i = 0; i < Registry::kCharactersPerSet; ++i) {
            const std::string raw = nx::plat::setting(std::string("P5R_COSTUME_ASSETS_") + character_names[i]);
            if (raw.empty()) continue;
            int profile = 0;
            const auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), profile);
            if (parsed.ec == std::errc{} && parsed.ptr == raw.data() + raw.size() && profile >= 0 && profile <= 16)
                selected_asset_profiles()[i] = static_cast<uint8_t>(profile);
        }
#endif
        for (uint8_t i = 0; i < Registry::kCharactersPerSet; ++i)
            registry.set_character_asset_profile(static_cast<Character>(i + 1), selected_asset_profiles()[i]);

        // Profile files are lowest priority; ambiguous cross-character paths are
        // omitted unless a global/local/named/model mapping already owns the path.
        std::map<std::string, std::pair<std::string, std::string>> profile_files;
        std::set<std::string> profile_conflicts;
        for (const ModSource& source : scan.sources) {
            for (const auto& [slot, files] : source.character_assets) {
                const uint8_t character = slot.first;
                if (character < 1 || character > Registry::kCharactersPerSet ||
                    slot.second == 0 || slot.second != selected_asset_profiles()[character - 1])
                    continue;
                for (const auto& [virtual_path, host_path] : files) {
                    const std::string key = canonical_cpk_key(virtual_path);
                    if (key.empty() || profile_conflicts.contains(key)) continue;
                    auto it = profile_files.find(key);
                    if (it != profile_files.end() && it->second.second != host_path.string()) {
                        profile_files.erase(it);
                        profile_conflicts.insert(key);
                    } else {
                        profile_files.insert_or_assign(key, std::make_pair(virtual_path, host_path.string()));
                    }
                }
            }
        }
        for (const auto& [key, file] : profile_files)
            if (!cpk_files.contains(key)) cpk_files.emplace(key, file);

#if defined(__ANDROID__)
        std::vector<std::pair<std::string, std::string>> costume_cpk_entries;
        costume_cpk_entries.reserve(cpk_files.size());
        for (const auto& [key, file] : cpk_files)
            costume_cpk_entries.push_back(file);
        if (!nx::set_costume_framework_cpk_entries(costume_cpk_entries))
            nx::log("p5r costume framework: failed to build CRI loose-asset overlay CPK");
#endif
        auto published = std::make_shared<const Registry>(std::move(registry));
        registry_snapshot().store(published, std::memory_order_release);
        // Revalidate persisted equipment context against the new mod registry. A removed
        // mod or changed slot allocation must never make an old ID point at another outfit.
        for (uint8_t i = 0; i < Registry::kCharactersPerSet; ++i) {
            const uint16_t observed = observed_equipped_costumes()[i].load(std::memory_order_acquire);
            if (!observed) continue;
            const auto character = static_cast<Character>(i + 1);
            observed_equipped_costumes()[i].store(
                published->resolve_equipped(character, observed), std::memory_order_release);
        }
    }
}

bool set_character_asset_profile(Character character, uint8_t profile) {
    const auto raw_character = static_cast<uint8_t>(character);
    if (raw_character < 1 || raw_character > Registry::kCharactersPerSet || profile > 16)
        return false;
    std::lock_guard lock(registry_update_mutex());
    const auto current = runtime_registry();
    if (!current) return false;
    Registry updated = *current;
    updated.set_character_asset_profile(character, profile);
    selected_asset_profiles()[raw_character - 1] = profile;
    registry_snapshot().store(std::make_shared<const Registry>(std::move(updated)),
                              std::memory_order_release);
    return true;
}
std::optional<std::string> resolve_item_name(uint16_t item_id) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_item_name(item_id) : std::nullopt;
}
int resolve_item_count(uint16_t item_id, int original_count, bool unlock_all_items) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_item_count(item_id, original_count, unlock_all_items) : original_count;
}
bool should_write_item_count(uint16_t item_id) {
    const auto snapshot = runtime_registry();
    return !snapshot || snapshot->should_write_item_count(item_id);
}
uint16_t observed_equipped_costume(Character character) {
    const uint8_t raw = static_cast<uint8_t>(character);
    if (raw < 1 || raw > Registry::kCharactersPerSet) return 0;
    return observed_equipped_costumes()[raw - 1].load(std::memory_order_acquire);
}

uint16_t resolve_gap_outfit_item_id(Character character, uint16_t current_item_id) {
    const auto snapshot = runtime_registry();
    const uint8_t raw = static_cast<uint8_t>(character);
    if (!snapshot || raw < 1 || raw > Registry::kCharactersPerSet ||
        !Registry::is_mod_outfit_id(current_item_id))
        return 0;

    const CostumeRecord* costume = snapshot->find(current_item_id);
    if (!costume || costume->character != character || !snapshot->is_active(current_item_id))
        return 0;

    // The PC framework substitutes a low, rotating outfit-set ID for GAP's internal
    // arithmetic. Mod IDs occupy sets 27..282; GAP only needs four safe scratch sets.
    // Preserve the mapping for the same equipped item and rotate if a new item would
    // otherwise produce the same synthetic ID, matching GetOutfitItemIdImpl.
    std::lock_guard<std::mutex> lock(registry_update_mutex());
    auto& state = gap_outfit_states()[raw - 1];
    if (state.original_id == current_item_id && state.mapped_id != 0)
        return state.mapped_id;

    const uint16_t set = static_cast<uint16_t>(
        (current_item_id - Registry::kFirstRegularOutfit) / Registry::kCharactersPerSet);
    auto safe_set = [](uint16_t value) {
        return static_cast<uint16_t>((value % 4) + Registry::kGameOutfitSets + 1);
    };
    uint16_t mapped_set = safe_set(set);
    if (state.mapped_id != 0) {
        const uint16_t previous_set = static_cast<uint16_t>(
            (state.mapped_id - Registry::kFirstRegularOutfit) / Registry::kCharactersPerSet);
        if (mapped_set == previous_set)
            mapped_set = safe_set(static_cast<uint16_t>(mapped_set + 1));
    }
    state.original_id = current_item_id;
    state.mapped_id = Registry::item_id_for(mapped_set, character);
    return state.mapped_id;
}

int resolve_gap_model_id(Character character, int original_model_id) {
    const uint8_t raw = static_cast<uint8_t>(character);
    if (raw < 1 || raw > Registry::kCharactersPerSet) return original_model_id;
    const uint16_t equipped = observed_equipped_costume(character);
    if (!Registry::is_mod_outfit_id(equipped)) return original_model_id;
    if (character == Character::Morgana)
        return resolve_emt_gap_model_id(character, original_model_id);
    const uint16_t synthetic_item = resolve_gap_outfit_item_id(character, equipped);
    if (synthetic_item < Registry::kFirstRegularOutfit) return original_model_id;
    const uint16_t synthetic_set = static_cast<uint16_t>(
        (synthetic_item - Registry::kFirstRegularOutfit) / Registry::kCharactersPerSet);
    return static_cast<int>(synthetic_set) + 150;
}

int resolve_emt_gap_model_id(Character character, int original_model_id) {
    if (character != Character::Morgana) return original_model_id;
    const uint16_t equipped = observed_equipped_costume(character);
    if (!Registry::is_mod_outfit_id(equipped)) return original_model_id;
    const auto snapshot = runtime_registry();
    if (!snapshot) return original_model_id;
    const CostumeRecord* record = snapshot->find(equipped);
    return record && record->character == character && snapshot->is_active(equipped)
        ? 51 : original_model_id;
}

uint16_t set_equipped_costume(Character character, uint16_t requested_item_id) {
    const auto snapshot = runtime_registry();
    const uint8_t raw = static_cast<uint8_t>(character);
    if (!snapshot || raw < 1 || raw > Registry::kCharactersPerSet) return requested_item_id;
    const uint16_t normalized = snapshot->resolve_equipped(character, requested_item_id);
    publish_equipped_costume(character, normalized);
    return normalized;
}

uint16_t normalize_loaded_equipped_costume(Character character, uint16_t loaded_item_id) {
    return set_equipped_costume(character, loaded_item_id);
}

uint16_t resolve_equipped(Character character, uint16_t requested_item_id) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_equipped(character, requested_item_id) : requested_item_id;
}

uint16_t resolve_costume_item_from_model_request(Character character, uint32_t model_id) {
    const uint8_t raw_character = static_cast<uint8_t>(character);
    if (raw_character < 1 || raw_character > Registry::kCharactersPerSet ||
        model_id < 150 || model_id >= 150 + Registry::kGameOutfitSets + Registry::kModOutfitSets)
        return 0;
    const auto snapshot = runtime_registry();
    if (!snapshot) return 0;
    const uint16_t set = static_cast<uint16_t>(model_id - 150);
    const uint16_t requested = Registry::item_id_for(set, character);
    // The PC source computes modelId as outfit-set + 150. Normalize unavailable
    // IDs with the same default/first-active/game-default fallback as save-load.
    return snapshot->resolve_equipped(character, requested);
}

std::optional<ResolvedCostumeModel> resolve_model(uint16_t item_id) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_model(item_id) : std::nullopt;
}

std::optional<ResolvedCostumeModel> resolve_equipped_model(Character character, uint16_t equipped_item_id) {
    const auto snapshot = runtime_registry();
    const uint8_t raw_character = static_cast<uint8_t>(character);
    if (!snapshot || raw_character < 1 || raw_character > Registry::kCharactersPerSet)
        return std::nullopt;
    const uint16_t valid_item_id = snapshot->resolve_equipped(character, equipped_item_id);
    const CostumeRecord* record = snapshot->find(valid_item_id);
    if (!record || record->character != character)
        return std::nullopt;
    return snapshot->resolve_model(valid_item_id);
}

std::optional<std::string> resolve_asset(uint16_t item_id, const std::string& asset_name) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_asset(item_id, asset_name) : std::nullopt;
}

std::optional<std::string> resolve_equipped_asset(Character character, uint16_t equipped_item_id,
                                                   const std::string& asset_name) {
    const auto snapshot = runtime_registry();
    const uint8_t raw_character = static_cast<uint8_t>(character);
    if (!snapshot || raw_character < 1 || raw_character > Registry::kCharactersPerSet)
        return std::nullopt;
    const uint16_t valid_item_id = snapshot->resolve_equipped(character, equipped_item_id);
    const CostumeRecord* record = snapshot->find(valid_item_id);
    if (!record || record->character != character)
        return std::nullopt;
    return snapshot->resolve_asset(valid_item_id, asset_name);
}

std::optional<ResolvedCostumeAsset> resolve_equipped_asset_binding(
    Character character, uint16_t equipped_item_id, const std::string& asset_name) {
    const auto snapshot = runtime_registry();
    const uint8_t raw_character = static_cast<uint8_t>(character);
    if (!snapshot || raw_character < 1 || raw_character > Registry::kCharactersPerSet)
        return std::nullopt;
    const uint16_t valid_item_id = snapshot->resolve_equipped(character, equipped_item_id);
    const CostumeRecord* record = snapshot->find(valid_item_id);
    if (!record || record->character != character) return std::nullopt;
    return snapshot->resolve_asset_binding(valid_item_id, asset_name);
}

std::optional<std::string> resolve_description(uint16_t item_id) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_description(item_id) : std::nullopt;
}

std::optional<std::string> resolve_bind_asset(uint16_t item_id, const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_bind_asset(item_id, virtual_path) : std::nullopt;
}

std::optional<std::string> resolve_global_bind_asset(const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_global_bind_asset(virtual_path) : std::nullopt;
}

std::optional<ResolvedModelBinding> resolve_runtime_model_binding(const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_model_binding(virtual_path) : std::nullopt;
}

std::optional<std::string> resolve_runtime_model_file(const std::string& virtual_path) {
    const auto binding = resolve_runtime_model_binding(virtual_path);
    return binding ? std::optional<std::string>(binding->host_path) : std::nullopt;
}

void publish_equipped_costume(Character character, uint16_t item_id) {
    const uint8_t raw = static_cast<uint8_t>(character);
    if (raw < 1 || raw > Registry::kCharactersPerSet) return;

    // Keep the observed state canonical regardless of which adapter publishes it.
    // Invalid, disabled, removed, or cross-character IDs must never leak into the
    // asset/GAP/EMT consumers as if they were equipped.
    const auto snapshot = runtime_registry();
    const uint16_t normalized = snapshot ? snapshot->resolve_equipped(character, item_id) : item_id;
    observed_equipped_costumes()[raw - 1].store(normalized, std::memory_order_release);
}

std::optional<std::string> resolve_runtime_asset(const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    if (!snapshot) return std::nullopt;

    // Costume model paths are exact registry-owned virtual paths; reject collisions in Registry.
    if (auto model = snapshot->resolve_model_file(virtual_path)) return model;
    if (auto named_asset = snapshot->resolve_asset_file(virtual_path))
        return named_asset->host_path;

    // Costume-local AddBind payloads are scoped by the currently equipped item.
    // IDs are published by the native model request hook; no guessed save-data
    // pointer is dereferenced from the filesystem thread.
    std::optional<std::string> match;
    for (uint8_t i = 1; i <= Registry::kCharactersPerSet; ++i) {
        const auto character = static_cast<Character>(i);
        const uint16_t observed = observed_equipped_costumes()[i - 1].load(std::memory_order_acquire);
        if (observed) {
            if (auto costume = snapshot->resolve_costume_bind_asset(
                    snapshot->resolve_equipped(character, observed), virtual_path)) {
                if (match && *match != *costume) return std::nullopt;
                match = std::move(costume);
            }
        }
    }
    if (match) return match;

    // Named PC framework payloads (cut-ins, portraits, BCDs and weapons) are
    // indexed by filename. Accept an exact basename match for loose-file opens;
    // reject cross-character collisions rather than selecting an arbitrary mod.
    std::string basename = virtual_path;
    const size_t slash = basename.find_last_of("/\\");
    if (slash != std::string::npos) basename.erase(0, slash + 1);
    for (uint8_t i = 1; i <= Registry::kCharactersPerSet; ++i) {
        const uint16_t observed = observed_equipped_costumes()[i - 1].load(std::memory_order_acquire);
        if (!observed) continue;
        const auto character = static_cast<Character>(i);
        const uint16_t valid = snapshot->resolve_equipped(character, observed);
        if (auto named = snapshot->resolve_asset(valid, basename)) {
            if (match && *match != *named) return std::nullopt;
            match = std::move(named);
        }
    }
    if (match) return match;

    // Global binds follow costume-local binds, matching the PC CostumeRegistry's
    // per-costume AddBind registration model.
    if (auto global = snapshot->resolve_global_bind_asset(virtual_path))
        return global;

    // Character profile payloads share the game's virtual namespace. Resolve only when
    // exactly one selected profile owns this path; ambiguous matches must fall through.
    for (uint8_t i = 1; i <= Registry::kCharactersPerSet; ++i) {
        const auto character = static_cast<Character>(i);
        const uint8_t profile = snapshot->character_asset_profile(character);
        if (profile == 0) continue;
        auto candidate = snapshot->resolve_character_asset(character, profile, virtual_path);
        if (!candidate) continue;
        if (match && *match != *candidate) return std::nullopt;
        match = std::move(candidate);
    }
    return match;
}

std::optional<std::string> resolve_costume_runtime_asset(Character character, uint16_t equipped_item_id,
                                                          const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    const uint8_t raw_character = static_cast<uint8_t>(character);
    if (!snapshot || raw_character < 1 || raw_character > Registry::kCharactersPerSet)
        return std::nullopt;

    // Match the PC CostumeRegistry's ToValidCostumeItemId behavior before selecting
    // costume-specific AddBind payloads. This keeps invalid/disabled IDs from routing
    // assets through an unrelated costume record.
    const uint16_t valid_item_id = snapshot->resolve_equipped(character, equipped_item_id);
    if (auto costume_bind = snapshot->resolve_costume_bind_asset(valid_item_id, virtual_path))
        return costume_bind;

    // PC CostumeFactory registers named optional files (cut-ins, portraits, BCDs,
    // weapon GMDs and PME scripts) as AddBind entries rooted at the costume folder.
    // Their virtual names are the costume-relative path, so match the basename too.
    std::string basename = virtual_path;
    const size_t slash = basename.find_last_of("/\\");
    if (slash != std::string::npos) basename.erase(0, slash + 1);
    if (auto named = snapshot->resolve_asset(valid_item_id, basename))
        return named;

    // Global AddBind mappings are shared by all equipped costumes and are lower
    // precedence than a costume-local mapping, matching the PC registry behavior.
    if (auto global = snapshot->resolve_global_bind_asset(virtual_path))
        return global;

    // Character profile assets are the equivalent of the PC CharacterAssetsHook.
    const uint8_t profile = snapshot->character_asset_profile(character);
    if (profile != 0) {
        if (auto character_asset = snapshot->resolve_character_asset(character, profile, virtual_path))
            return character_asset;
    }
    return std::nullopt;
}

uint8_t selected_character_asset_profile(Character character) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->character_asset_profile(character) : 0;
}
std::optional<std::string> resolve_character_asset(Character character, uint8_t profile, const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_character_asset(character, profile, virtual_path) : std::nullopt;
}
std::optional<std::string> resolve_character_asset(Character character, const std::string& virtual_path) {
    const auto snapshot = runtime_registry();
    return snapshot ? snapshot->resolve_character_asset(character, snapshot->character_asset_profile(character), virtual_path) : std::nullopt;
}

}
