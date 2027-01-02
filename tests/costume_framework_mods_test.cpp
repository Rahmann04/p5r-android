#include "costume_framework_mods.h"
#include <cassert>
#include <filesystem>
#include <fstream>
using namespace nx::p5r::costumes;
namespace fs=std::filesystem;
static void touch(const fs::path&p,const std::string&data="test"){fs::create_directories(p.parent_path());std::ofstream o(p,std::ios::binary);o<<data;}
int main(){
 const fs::path base=fs::temp_directory_path()/"p5r_costume_discovery_test";std::error_code ec;fs::remove_all(base,ec);
 const fs::path low=base/"mods/LowPack/romfs",high=base/"mods/HighPack/romfs";
 touch(low/"costumes/joker/Blue Suit.GMD");
 touch(low/"costumes/joker/Blue Suit/config.yaml","name: \"Neon # Joker\"\nis_default: true\ncharacter_assets: Slot_2\n");
 touch(low/"costumes/joker/Blue Suit/description.msg");
 touch(low/"costumes/joker/Blue Suit/bind/Content/sample.bin");
 touch(low/"costumes/bind/Content/global-costume.bin");
 touch(low/"costumes/Ann/Red Dress/config.yaml","is_default: false\ncharacter_assets: Slot_2invalid\n");
 touch(high/"costumes/Joker/Gold Suit.gmd");touch(high/"costumes/Ryuji/Invalid.txt");touch(high/"bind/Content/global.bin");
 touch(low/"characters/Joker/1/gui/face.bin");touch(low/"characters/Joker/1/femulator/spd/face.spd");
 touch(low/"characters/Sumire/16/gui/face.bin");touch(low/"characters/Ann/17/ignored.bin");touch(low/"characters/Unknown/1/ignored.bin");
 // Empty directories are not costume replacements; they must not consume registry slots.
 fs::create_directories(low/"costumes/Makoto/Empty Placeholder/Nested");
 fs::create_directories(low/"costumes/Makoto/Empty Bind Only/bind/Nested/Empty");
 // Host paths must never leak into CRI-relative bind keys.
 touch(low/"costumes/Joker/Blue Suit/bind/MODEL/normal.bin");

 const fs::path direct=base/"mods/DirectPack";
 touch(direct/"characters/Futaba/3/gui/portrait.bin");
 touch(direct/"costumes/Makoto/Direct Suit.gmd");
 const auto result=discover_mod_entries({low,high});
 const auto direct_result=discover_mod_entries({direct});
 assert(direct_result.sources.size()==1&&direct_result.sources[0].owner_mod=="DirectPack");
 assert(direct_result.sources[0].has_character_assets&&direct_result.sources[0].has_costumes);
 assert(direct_result.entries.size()==1&&direct_result.entries[0].owner_mod=="DirectPack");
 assert(result.sources.size()==2&&result.sources[0].has_costumes&&result.sources[0].has_bind&&result.sources[0].has_character_assets);
 assert(result.sources[0].character_assets.size()==2);
 assert(result.sources[0].character_assets.at({static_cast<uint8_t>(Character::Joker),1}).size()==2);
 assert(result.sources[0].character_assets.at({static_cast<uint8_t>(Character::Sumire),16}).size()==1);
 assert(result.sources[0].costumes_bind_root==low/"costumes/bind");
 assert(result.sources[0].global_bind_assets.size()==1);
 assert(result.sources[0].global_bind_assets.at("Content/global-costume.bin")==low/"costumes/bind/Content/global-costume.bin");
 assert(result.sources[1].global_bind_assets.size()==1);
 assert(result.sources[1].global_bind_assets.at("Content/global.bin")==high/"bind/Content/global.bin");
 assert(!result.sources[1].has_costumes&&result.sources[1].has_bind&&result.entries.size()==3);
 for(const auto& e:result.entries)
  assert(!(e.character==Character::Makoto&&(e.display_name=="Empty Placeholder"||e.display_name=="Empty Bind Only")));
 bool new_joker=false,ann_override=false,high_joker=false;
 for(const auto&e:result.entries){
  if(e.owner_mod=="LowPack"&&e.character==Character::Joker&&e.kind==ModEntryKind::NewOutfit&&e.display_name=="Blue Suit"){
   new_joker=true;assert(e.config_valid);assert(!e.config_file.empty()&&!e.description_file.empty()&&!e.bind_root.empty());
   assert(e.config.has_name&&e.config.name=="Neon # Joker"&&e.config.is_default&&e.config.character_assets==2);
   assert(e.bind_assets.size()==2);
   assert(e.bind_assets.at("Content/sample.bin")==low/"costumes/joker/Blue Suit/bind/Content/sample.bin");
   assert(e.bind_assets.at("MODEL/normal.bin")==low/"costumes/Joker/Blue Suit/bind/MODEL/normal.bin");
  }
  if(e.owner_mod=="LowPack"&&e.character==Character::Ann&&e.kind==ModEntryKind::ExistingOutfitReplacement){
   ann_override=true;assert(!e.config_valid);assert(e.model_file.empty()&&!e.config_file.empty()&&!e.config.is_default&&e.config.character_assets==0);
  }
  if(e.owner_mod=="HighPack"&&e.character==Character::Joker&&e.display_name=="Gold Suit")high_joker=true;
 }
 assert(new_joker&&ann_override&&high_joker);assert(!result.warnings.empty());fs::remove_all(base,ec);return 0;
}
