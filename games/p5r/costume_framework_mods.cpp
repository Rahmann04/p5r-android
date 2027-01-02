#include "costume_framework_mods.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>
#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>
namespace nx::p5r::costumes {
namespace fs=std::filesystem;
namespace {
struct CharacterFolder{const char*name;Character character;};
constexpr std::array<CharacterFolder,10> kCharacters{{
 {"Joker",Character::Joker},{"Ryuji",Character::Ryuji},{"Morgana",Character::Morgana},{"Ann",Character::Ann},{"Yusuke",Character::Yusuke},
 {"Makoto",Character::Makoto},{"Haru",Character::Haru},{"Futaba",Character::Futaba},{"Akechi",Character::Akechi},{"Sumire",Character::Sumire}
}};
// Keep this list aligned with CostumeFactory::AddCostumeFiles in the PC framework.
// These are discovered as optional per-costume payloads; runtime consumers are added separately.
constexpr std::array<const char*,15> kNamedAssets{{
 "aoa_goodbye.bcd","futaba_skill.bcd","futaba_goodbye_1.bcd","futaba_goodbye_2.bcd","futaba_goodbye_3.bcd",
 "battle_cutin.dds","aoa_portrait.dds","melee_weapon.gmd","melee_weapon_r.gmd","melee_weapon_l.gmd",
 "ranged_weapon.gmd","ranged_weapon_r.gmd","ranged_weapon_l.gmd","music.pme","battle.theme.pme"
}};
std::string trim(std::string s){
 auto ws=[](unsigned char c){return std::isspace(c)!=0;};
 while(!s.empty()&&ws(static_cast<unsigned char>(s.front())))s.erase(s.begin());
 while(!s.empty()&&ws(static_cast<unsigned char>(s.back())))s.pop_back();
 return s;
}
std::string lower(std::string s){for(char&c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;}
std::string unquote(std::string s){
 s=trim(std::move(s));if(s.size()>=2&&((s.front()=='"'&&s.back()=='"')||(s.front()=='\''&&s.back()=='\'')))return s.substr(1,s.size()-2);return s;
}
bool parse_bool(const std::string&v,bool&out){const auto s=lower(trim(v));if(s=="true"){out=true;return true;}if(s=="false"){out=false;return true;}return false;}
bool parse_integer(const std::string& text,int& value){
 const std::string s=trim(text);if(s.empty())return false;
 const char* first=s.data();const char* last=first+s.size();
 const auto parsed=std::from_chars(first,last,value);
 return parsed.ec==std::errc{}&&parsed.ptr==last;
}
bool parse_assets(const std::string&v,uint8_t&out){
 const auto s=lower(trim(v));if(s=="default"){out=0;return true;}
 if(s.rfind("slot_",0)==0){int n=0;if(parse_integer(s.substr(5),n)&&n>=1&&n<=16){out=static_cast<uint8_t>(n);return true;}return false;}
 int n=0;if(parse_integer(s,n)&&n>=0&&n<=16){out=static_cast<uint8_t>(n);return true;}
 return false;
}
std::string strip_comment(const std::string& line){
 char quote=0;bool escaped=false;
 for(size_t i=0;i<line.size();++i){const char c=line[i];
  if(quote=='"'){if(escaped){escaped=false;continue;}if(c=='\\'){escaped=true;continue;}if(c=='"')quote=0;continue;}
  if(quote=='\''){if(c=='\'')quote=0;continue;}
  if(quote)continue;
  if(c=='"'||c=='\''){quote=c;continue;}
  if(c=='#')return line.substr(0,i);
 }
 return line;
}
// Deliberately supports the framework's flat scalar config keys only, not arbitrary YAML.
bool parse_config(const fs::path&path,CostumeConfig&config,std::vector<std::string>&warnings){
 std::ifstream in(path);if(!in){warnings.push_back("Cannot read config: "+path.string());return false;}
 std::string line;size_t line_no=0;bool valid=true;
 while(std::getline(in,line)){++line_no;line=strip_comment(line);
  line=trim(std::move(line));if(line.empty())continue;const auto colon=line.find(':');
  if(colon==std::string::npos){warnings.push_back("Unsupported config line "+std::to_string(line_no)+": "+path.string());valid=false;continue;}
  const auto key=lower(trim(line.substr(0,colon)));const auto value=unquote(line.substr(colon+1));
  if(key=="name"){config.name=value;config.has_name=!value.empty();}
  else if(key=="is_default"){if(!parse_bool(value,config.is_default)){warnings.push_back("Invalid is_default at "+path.string());valid=false;}}
  else if(key=="character_assets"){if(!parse_assets(value,config.character_assets)){warnings.push_back("Invalid character_assets at "+path.string());valid=false;}}
 }
 return valid;
}
bool gmd(const fs::path&p){return lower(p.extension().string())==".gmd";}
bool regular(const fs::path&p){std::error_code e;auto s=fs::symlink_status(p,e);return !e&&fs::is_regular_file(s)&&!fs::is_symlink(s);}
bool directory(const fs::path&p){std::error_code e;auto s=fs::symlink_status(p,e);return !e&&fs::is_directory(s)&&!fs::is_symlink(s);}
std::string filename(const fs::path&p){auto v=p.filename().u8string();return std::string(v.begin(),v.end());}
// CRI bind destinations are virtual paths, never host paths. Reject rooted paths and
// traversal components before they enter the registry; checking only a "../" prefix
// misses embedded traversal such as "MODEL/../../outside.bin".
bool safe_virtual_path(const fs::path& relative){
 if(relative.empty()||relative.is_absolute()||relative.has_root_name()||relative.has_root_directory())return false;
 for(const auto& component:relative){
  const std::string part=component.generic_string();
  if(part.empty()||part=="."||part==".."||part.find('\\')!=std::string::npos||part.find(':')!=std::string::npos)return false;
 }
 return true;
}
bool has_costume_payload(const fs::path& folder){
 if(!directory(folder))return false;
 if(regular(folder/"costume.gmd")||regular(folder/"config.yaml")||regular(folder/"description.msg"))return true;
 for(const char* name:kNamedAssets)if(regular(folder/name))return true;
 const fs::path bind=folder/"bind";
 if(directory(bind)){
  std::error_code ec;
  fs::recursive_directory_iterator it(bind,fs::directory_options::skip_permission_denied,ec),end;
  for(;!ec&&it!=end;it.increment(ec))
   if(regular(it->path()))return true;
 }
 return false;
}
void collect(ModEntry&item,const fs::path&folder,ModScanResult&result){
 if(!directory(folder))return;const fs::path cfg=folder/"config.yaml",desc=folder/"description.msg";
 if(regular(cfg)){item.config_file=cfg;CostumeConfig parsed;item.config_valid=parse_config(cfg,parsed,result.warnings);if(item.config_valid)item.config=std::move(parsed);}
 if(regular(desc))item.description_file=desc;
 const fs::path bind=folder/"bind";
 if(directory(bind)){
  item.bind_root=bind;
  std::error_code ec;
  fs::recursive_directory_iterator it(bind,fs::directory_options::skip_permission_denied,ec),end;
  if(ec)result.warnings.push_back("Cannot enumerate costume bind folder: "+bind.string());
  for(;it!=end;it.increment(ec)){
   if(ec){result.warnings.push_back("Costume bind enumeration stopped: "+bind.string());break;}
   const fs::path file=it->path();
   if(!regular(file))continue;
   const fs::path relative=file.lexically_relative(bind);
   if(!safe_virtual_path(relative))continue;
   item.bind_assets.insert_or_assign(relative.generic_string(),file);
  }
 }
 for(const char*n:kNamedAssets){const fs::path p=folder/n;if(regular(p))item.assets.emplace(n,p);}
}
void scan_character(const fs::path&root,const fs::path&costumes,const std::string&owner,Character ch,ModScanResult&r){
 std::vector<ModEntry> found;std::error_code ec;fs::directory_iterator it(root,ec),end;
 if(ec){r.warnings.push_back("Cannot enumerate character folder: "+root.string());return;}
 for(;it!=end;it.increment(ec)){if(ec){r.warnings.push_back("Directory enumeration stopped: "+root.string());break;}
  const fs::path p=it->path();
  if(regular(p)&&gmd(p)){ModEntry e;e.character=ch;e.kind=ModEntryKind::NewOutfit;e.owner_mod=owner;e.display_name=p.stem().string();e.costume_root=costumes;e.model_file=p;collect(e,p.parent_path()/p.stem(),r);found.push_back(std::move(e));continue;}
  if(!directory(p)||!has_costume_payload(p))continue;
  ModEntry e;e.character=ch;e.kind=ModEntryKind::ExistingOutfitReplacement;e.owner_mod=owner;e.display_name=filename(p);e.costume_root=costumes;
  const fs::path model=p/"costume.gmd";if(regular(model))e.model_file=model;collect(e,p,r);found.push_back(std::move(e));
 }
 std::sort(found.begin(),found.end(),[](const ModEntry&a,const ModEntry&b){return a.display_name<b.display_name;});
 r.entries.insert(r.entries.end(),std::make_move_iterator(found.begin()),std::make_move_iterator(found.end()));
}
}
ModScanResult discover_mod_entries(const std::vector<fs::path>&roots){
 ModScanResult r;
 for(const auto&root:roots){ModSource s;s.mod_root=root;
  s.owner_mod=(root.filename()=="romfs")?root.parent_path().filename().string():root.filename().string();
  s.costumes_root=root/"costumes";s.bind_root=root/"bind";s.costumes_bind_root=s.costumes_root/"bind";s.has_costumes=directory(s.costumes_root);s.has_bind=directory(s.bind_root)||directory(s.costumes_bind_root);
  s.characters_root=root/"characters";s.has_character_assets=directory(s.characters_root);
  if(!s.has_costumes&&!s.has_bind&&!s.has_character_assets)continue;
  auto collect_global=[&](const fs::path& bind_root){
   if(!directory(bind_root))return;
   std::error_code bind_ec;
   fs::recursive_directory_iterator bind_it(bind_root,fs::directory_options::skip_permission_denied,bind_ec),bind_end;
   if(bind_ec){r.warnings.push_back("Cannot enumerate global bind folder: "+bind_root.string());return;}
   for(;bind_it!=bind_end;bind_it.increment(bind_ec)){
    if(bind_ec){r.warnings.push_back("Global bind enumeration stopped: "+bind_root.string());break;}
    const fs::path file=bind_it->path();
    if(!regular(file))continue;
    const fs::path relative=file.lexically_relative(bind_root);
    if(!safe_virtual_path(relative))continue;
    s.global_bind_assets.insert_or_assign(relative.generic_string(),file);
   }
  };
  collect_global(s.bind_root);
  collect_global(s.costumes_bind_root);
  if(s.has_character_assets){
   std::error_code char_ec;fs::directory_iterator char_it(s.characters_root,char_ec),char_end;
   if(char_ec)r.warnings.push_back("Cannot enumerate character assets folder: "+s.characters_root.string());
   for(;!char_ec&&char_it!=char_end;char_it.increment(char_ec)){
    if(char_ec)break;if(!directory(char_it->path()))continue;
    const auto char_name=lower(filename(char_it->path()));
    const auto character=std::find_if(kCharacters.begin(),kCharacters.end(),[&](const CharacterFolder& item){return char_name==lower(item.name);});
    if(character==kCharacters.end())continue;
    std::error_code profile_ec;fs::directory_iterator profile_it(char_it->path(),profile_ec),profile_end;
    for(;!profile_ec&&profile_it!=profile_end;profile_it.increment(profile_ec)){
     if(profile_ec)break;if(!directory(profile_it->path()))continue;
     int profile=-1;const std::string profile_name=filename(profile_it->path());
     if(!parse_integer(profile_name,profile)||profile<0||profile>16)continue;
     std::map<std::string,fs::path> payloads;std::error_code payload_ec;
     fs::recursive_directory_iterator payload_it(profile_it->path(),fs::directory_options::skip_permission_denied,payload_ec),payload_end;
     if(payload_ec)continue;
     for(;!payload_ec&&payload_it!=payload_end;payload_it.increment(payload_ec)){
      if(payload_ec)break;const fs::path file=payload_it->path();if(!regular(file))continue;
      const fs::path relative=file.lexically_relative(profile_it->path());if(!safe_virtual_path(relative))continue;
      payloads.insert_or_assign(relative.generic_string(),file);
     }
     if(!payloads.empty())s.character_assets.insert_or_assign({static_cast<uint8_t>(character->character),static_cast<uint8_t>(profile)},std::move(payloads));
     if(payload_ec)r.warnings.push_back("Character asset slot enumeration stopped: "+profile_it->path().string());
    }
   }
  }
  r.sources.push_back(s);
  if(!s.has_costumes)continue;
  std::error_code ec;fs::directory_iterator it(s.costumes_root,ec),end;
  if(ec){r.warnings.push_back("Cannot enumerate costumes directory: "+s.costumes_root.string());continue;}
  for(;it!=end;it.increment(ec)){if(ec){r.warnings.push_back("Directory enumeration stopped: "+s.costumes_root.string());break;}
   if(!directory(it->path()))continue;const auto name=lower(filename(it->path()));
   const auto ch=std::find_if(kCharacters.begin(),kCharacters.end(),[&](const CharacterFolder&f){return name==lower(f.name);});
   if(ch!=kCharacters.end())scan_character(it->path(),s.costumes_root,s.owner_mod,ch->character,r);
  }
 }
 return r;
}
}
