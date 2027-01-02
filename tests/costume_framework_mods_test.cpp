#include "costume_framework_mods.h"
#include <cassert>
#include <filesystem>
#include <fstream>
using namespace nx::p5r::costumes;
namespace fs=std::filesystem;
static void touch(const fs::path&p){fs::create_directories(p.parent_path());std::ofstream o(p,std::ios::binary);o<<"test";}
int main(){
 const fs::path base=fs::temp_directory_path()/"p5r_costume_discovery_test";
 std::error_code ec;fs::remove_all(base,ec);
 const fs::path low=base/"mods/LowPack/romfs",high=base/"mods/HighPack/romfs";
 touch(low/"costumes/joker/Blue Suit.GMD");
 touch(low/"costumes/joker/Blue Suit/config.yaml");
 touch(low/"costumes/joker/Blue Suit/description.msg");
 touch(low/"costumes/joker/Blue Suit/bind/Content/sample.bin");
 touch(low/"costumes/Ann/Red Dress/config.yaml");
 touch(high/"costumes/Joker/Gold Suit.gmd");
 touch(high/"costumes/Ryuji/Invalid.txt");
 touch(high/"bind/Content/global.bin");
 const auto result=discover_mod_entries({low,high});
 assert(result.sources.size()==2);
 assert(result.sources[0].has_costumes&&!result.sources[0].has_bind);
 assert(!result.sources[1].has_costumes&&result.sources[1].has_bind);
 assert(result.entries.size()==3);
 bool new_joker=false,ann_override=false,high_joker=false;
 for(const auto&e:result.entries){
  if(e.owner_mod=="LowPack"&&e.character==Character::Joker&&e.kind==ModEntryKind::NewOutfit&&e.display_name=="Blue Suit"){
   new_joker=true;assert(!e.config_file.empty()&&!e.description_file.empty()&&!e.bind_root.empty());
  }
  if(e.owner_mod=="LowPack"&&e.character==Character::Ann&&e.kind==ModEntryKind::ExistingOutfitReplacement){
   ann_override=true;assert(e.model_file.empty()&&!e.config_file.empty());
  }
  if(e.owner_mod=="HighPack"&&e.character==Character::Joker&&e.display_name=="Gold Suit")high_joker=true;
 }
 assert(new_joker&&ann_override&&high_joker);fs::remove_all(base,ec);return 0;
}
