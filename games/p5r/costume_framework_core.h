#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
namespace nx::p5r::costumes {
enum class Character : uint8_t { Joker=1,Ryuji,Morgana,Ann,Yusuke,Makoto,Haru,Futaba,Akechi,Sumire };
struct CostumeConfig { std::string name; bool has_name=false; bool is_default=false; uint8_t character_assets=0; };
struct ResolvedCostumeModel {
 std::string virtual_path;
 std::string host_path;
};
struct ResolvedModelBinding {
 Character character=Character::Joker;
 uint16_t item_id=0;
 std::string host_path;
};
struct ResolvedCostumeAsset {
 Character character=Character::Joker;
 uint16_t item_id=0;
 std::string virtual_path;
 std::string host_path;
};
struct CostumeRecord {
 Character character=Character::Joker;
 uint16_t item_id=0;
 bool enabled=false,game_costume=false;
 CostumeConfig config;
 std::string name;
 // Immutable built-in identity; config.name may change the displayed name.
 std::string catalog_name;
 std::string owner_mod,model_bind_path,model_file_path,description_path,bind_root;
 std::map<std::string,std::string> assets;
 std::map<std::string,std::string> asset_bind_paths;
 std::map<std::string,std::string> bind_assets;
};
class Registry {
public:
 static constexpr uint16_t kOutfitBase=0x7000,kFirstRegularOutfit=0x7010,kGameOutfitSets=27,kModOutfitSets=256,kCharactersPerSet=10;
 static constexpr uint16_t kFirstModOutfit=kFirstRegularOutfit+kGameOutfitSets*kCharactersPerSet;
 static constexpr uint16_t kOutfitEndExclusive=kFirstRegularOutfit+(kGameOutfitSets+kModOutfitSets)*kCharactersPerSet;
 Registry();
 // PC VirtualOutfitsSection.IsOutfit covers the entire reserved 0x7000..0x7FFF range,
 // including unused IDs which must be hidden from inventory and receive the fallback name.
 static constexpr bool is_outfit_id(uint32_t id){return id>=kOutfitBase&&id<0x8000;}
 // Only this subrange has an actual row in the expanded ITEM.TBL virtual section.
 static constexpr bool is_virtual_outfit_entry_id(uint32_t id){return id>=kOutfitBase&&id<kOutfitEndExclusive;}
 static constexpr bool is_mod_outfit_id(uint32_t id){return id>=kFirstModOutfit&&id<kFirstRegularOutfit+(kGameOutfitSets+kModOutfitSets)*kCharactersPerSet;}
 static constexpr uint16_t item_id_for(uint16_t set,Character c){return static_cast<uint16_t>(kFirstRegularOutfit+set*kCharactersPerSet+static_cast<uint8_t>(c)-1);}
 bool register_game_costume(Character,uint16_t,std::string,bool enabled=true);
 std::optional<uint16_t> register_mod_costume(Character,std::string,std::string,std::string,CostumeConfig={});
 bool update_costume(uint16_t,const CostumeConfig&,std::string model_bind_path={});
 bool apply_mod_metadata(uint16_t,const std::string& owner_mod,const CostumeConfig&,
                         const std::string& model_bind_path,const std::string& model_file_path,
                         const std::string& description_path,
                         const std::string& bind_root,const std::map<std::string,std::string>& assets,
                         bool has_config,
                         const std::map<std::string,std::string>& bind_assets,
                         const std::map<std::string,std::string>& asset_bind_paths={});
 bool set_enabled(uint16_t,bool);
 void set_character_asset_profile(Character,uint8_t);
 uint8_t character_asset_profile(Character) const;
 const CostumeRecord* find(uint16_t) const;
 CostumeRecord* find(uint16_t);
 // Exact case-insensitive match against immutable built-in catalog identity.
 std::optional<uint16_t> find_game_costume(Character,const std::string& catalog_name) const;
 bool is_active(uint16_t) const;
 // PC ItemNameHook / ItemCountHook behavior, adapted to the Android registry.
 std::optional<std::string> resolve_item_name(uint16_t item_id) const;
 int resolve_item_count(uint16_t item_id, int original_count, bool unlock_all_items=false) const;
 bool should_write_item_count(uint16_t item_id) const;
 uint16_t resolve_equipped(Character,uint16_t) const;
 std::vector<uint16_t> active_costumes(Character) const;
 void apply_global_bind_assets(const std::map<std::string,std::string>&);
 void apply_character_assets(Character,uint8_t,const std::map<std::string,std::string>&);
 std::optional<std::string> resolve_character_asset(Character,uint8_t,const std::string&) const;
 const std::map<std::string,std::string>& global_bind_assets() const { return global_bind_assets_; }
 // Returns both sides of the PC AddBind mapping; no CRI redirection is performed here.
 std::optional<ResolvedCostumeModel> resolve_model(uint16_t costume_id) const;
 // Resolve a unique registered model by its CRI virtual bind path; collisions are rejected.
 std::optional<ResolvedModelBinding> resolve_model_binding(const std::string& virtual_path) const;
 std::optional<std::string> resolve_model_file(const std::string& virtual_path) const;
 // Resolve optional PC framework assets (cut-ins, portraits, weapons and BCD payloads).
 std::optional<std::string> resolve_asset(uint16_t costume_id,const std::string& asset_name) const;
 std::optional<ResolvedCostumeAsset> resolve_asset_binding(uint16_t costume_id,const std::string& asset_name) const;
 std::optional<ResolvedCostumeAsset> resolve_asset_file(const std::string& virtual_path) const;
 std::optional<std::string> resolve_description(uint16_t costume_id) const;
 // Resolve a CRI-relative bind destination; costume-local payloads override global binds.
 std::optional<std::string> resolve_bind_asset(uint16_t costume_id,const std::string& virtual_path) const;
 // Costume-local only; does not fall through to global bind mappings.
 std::optional<std::string> resolve_costume_bind_asset(uint16_t costume_id,const std::string& virtual_path) const;
 std::optional<std::string> resolve_global_bind_asset(const std::string& virtual_path) const;
private:
 static constexpr size_t index(Character c){return static_cast<size_t>(c)-1;}
 std::map<uint16_t,CostumeRecord> records_;
 std::map<std::string,std::string> global_bind_assets_;
 std::array<uint8_t,kCharactersPerSet> character_asset_profiles_{};
 std::array<uint16_t,kCharactersPerSet> game_default_ids_{};
 std::array<std::map<uint8_t,std::map<std::string,std::string>>,kCharactersPerSet> character_assets_{};
};
}
