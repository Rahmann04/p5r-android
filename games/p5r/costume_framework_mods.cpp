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
constexpr std::array<CharacterFolder,10> kCharacters{{
 {"Joker",Character::Joker},{"Ryuji",Character::Ryuji},{"Morgana",Character::Morgana},
 {"Ann",Character::Ann},{"Yusuke",Character::Yusuke},{"Makoto",Character::Makoto},
 {"Haru",Character::Haru},{"Futaba",Character::Futaba},{"Akechi",Character::Akechi},{"Sumire",Character::Sumire}
}};
constexpr std::array<const char*,13> kNamedAssets{{
 "aoa_goodbye.bcd","futaba_skill.bcd","futaba_goodbye_1.bcd","futaba_goodbye_2.bcd",
 "futaba_goodbye_3.bcd","battle_cutin.dds","aoa_portrait.dds","melee_weapon.gmd",
 "melee_weapon_r.gmd","melee_weapon_l.gmd","ranged_weapon.gmd","ranged_weapon_r.gmd","ranged_weapon_l.gmd"
}};
std::string lower_ascii(std::string s) {
 for(char& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
 return s;
}
bool has_gmd_extension(const fs::path& p){return lower_ascii(p.extension().string())==".gmd";}
bool safe_regular_file(const fs::path& p){
 std::error_code ec;const auto s=fs::symlink_status(p,ec);
 return !ec&&fs::is_regular_file(s)&&!fs::is_symlink(s);
}
bool safe_directory(const fs::path& p){
 std::error_code ec;const auto s=fs::symlink_status(p,ec);
 return !ec&&fs::is_directory(s)&&!fs::is_symlink(s);
}
std::string utf8_name(const fs::path& p){
 const auto v=p.filename().u8string();return std::string(v.begin(),v.end());
}
bool has_any_file(const fs::path& dir){
 std::error_code ec;
 for(fs::directory_iterator it(dir,ec),end;!ec&&it!=end;it.increment(ec))
  if(safe_regular_file(it->path())||safe_directory(it->path()))return true;
 return false;
}
void collect_optional_files(ModEntry& item,const fs::path& folder){
 if(!safe_directory(folder))return;
 const fs::path config=folder/"config.yaml",description=folder/"description.msg";
 if(safe_regular_file(config))item.config_file=config;
 if(safe_regular_file(description))item.description_file=description;
 const fs::path bind=folder/"bind";if(safe_directory(bind))item.bind_root=bind;
 for(const char* name:kNamedAssets){const fs::path asset=folder/name;
  if(safe_regular_file(asset))item.assets.emplace(name,asset);}
}
void scan_character(const fs::path& char_root,const fs::path& costume_root,
 const std::string& owner,Character character,ModScanResult& result){
 std::vector<ModEntry> found;std::error_code ec;
 fs::directory_iterator it(char_root,ec),end;
 if(ec){result.warnings.push_back("Cannot enumerate character folder: "+char_root.string());return;}
 for(;it!=end;it.increment(ec)){
  if(ec){result.warnings.push_back("Directory enumeration stopped: "+char_root.string());break;}
  const fs::path path=it->path();
  if(safe_regular_file(path)&&has_gmd_extension(path)){
   ModEntry item;item.character=character;item.kind=ModEntryKind::NewOutfit;
   item.owner_mod=owner;item.display_name=path.stem().string();item.costume_root=costume_root;
   item.model_file=path;collect_optional_files(item,path.parent_path()/path.stem());
   found.push_back(std::move(item));continue;
  }
  if(!safe_directory(path)||!has_any_file(path))continue;
  ModEntry item;item.character=character;item.kind=ModEntryKind::ExistingOutfitReplacement;
  item.owner_mod=owner;item.display_name=utf8_name(path);item.costume_root=costume_root;
  const fs::path model=path/"costume.gmd";if(safe_regular_file(model))item.model_file=model;
  collect_optional_files(item,path);found.push_back(std::move(item));
 }
 std::sort(found.begin(),found.end(),[](const ModEntry&a,const ModEntry&b){return a.display_name<b.display_name;});
 result.entries.insert(result.entries.end(),std::make_move_iterator(found.begin()),std::make_move_iterator(found.end()));
}
}
ModScanResult discover_mod_entries(const std::vector<fs::path>& roots){
 ModScanResult result;
 for(const fs::path& root:roots){
  ModSource source;source.mod_root=root;source.owner_mod=root.parent_path().filename().string();
  source.costumes_root=root/"costumes";source.bind_root=root/"bind";
  source.has_costumes=safe_directory(source.costumes_root);source.has_bind=safe_directory(source.bind_root);
  if(!source.has_costumes&&!source.has_bind)continue;
  result.sources.push_back(source);if(!source.has_costumes)continue;
  std::error_code ec;fs::directory_iterator it(source.costumes_root,ec),end;
  if(ec){result.warnings.push_back("Cannot enumerate costumes directory: "+source.costumes_root.string());continue;}
  for(;it!=end;it.increment(ec)){
   if(ec){result.warnings.push_back("Directory enumeration stopped: "+source.costumes_root.string());break;}
   if(!safe_directory(it->path()))continue;
   const std::string folder=lower_ascii(utf8_name(it->path()));
   const auto ch=std::find_if(kCharacters.begin(),kCharacters.end(),
    [&](const CharacterFolder& f){return folder==lower_ascii(f.name);});
   if(ch!=kCharacters.end())scan_character(it->path(),source.costumes_root,source.owner_mod,ch->character,result);
  }
 }
 return result;
}
} // namespace nx::p5r::costumes
