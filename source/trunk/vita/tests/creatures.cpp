
#include "vita_trader_model.h"
#include "vita_pda.h"
#include <fstream>
#include <filesystem>
#include <cassert>
#include <cstdio>
#include <cmath>
std::vector<uint8_t>get(std::filesystem::path p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]);

 const char*files[]={"escape","escape","garbage","agroprom","garbage"};
 const char*ids[]={"esc_wolf","esc_shustryi","gar_seriy","agr_krot","gar_hellcar"};
 const unsigned expected[]={434,196,511,507,594};
 for(unsigned i=0;i<5;++i){
  auto bytes=get(root/(std::string("config/gameplay/character_desc_")+files[i]+".xml"));unsigned rank=0;
  assert(vita_read_character_rank(std::string(bytes.begin(),bytes.end()),ids[i],rank)&&rank==expected[i]);
 }
 unsigned rank=0;assert(vita_read_character_rank("<specific_character id=\"test\"><rank> \n 12\t</rank></specific_character>","test",rank)&&rank==12);
 assert(!vita_read_character_rank("<specific_character id=\"test\"><rank>-1</rank></specific_character>","test",rank));
 printf("Original ranks: Wolf 434, Nimble 196, Seriy 511, Mole 507, Bes 594\n");
 auto documents=get(root/"meshes/equipments/item_merger.ogf");std::vector<VitaStalkerMesh>doc;
 assert(read_vita_weapon_world(documents.data(),documents.size(),doc)&&!doc.empty());
 printf("Original military document case parsed: %zu meshes\n",doc.size());
 for(unsigned i=0;i<3;++i){
  auto b=get(root/(i==2?"meshes/actors/barman/barman.ogf":i?"meshes/monsters/kontroler/kontroler_2.ogf":"meshes/monsters/krovosos/krovosos.ogf"));
  auto m=get(root/(i==2?"meshes/actors/barman_animation.omf":i?"meshes/monsters/kontroller.omf":"meshes/monsters/bloodsucker_animations.omf"));
  std::vector<VitaStalkerMesh>parts;VitaCreatureRanges ranges;
  assert(read_vita_creature_model(b.data(),b.size(),m.data(),m.size(),i,parts,ranges));
  size_t bytes=0;
  for(const auto&p:parts){assert(!p.vertices.empty()&&!p.indices.empty());bytes+=p.walk_positions.size()*4;
   for(float n:p.walk_positions)assert(std::isfinite(n));}
  assert(bytes<=8*1024*1024);for(auto&r:ranges)assert(r.count&&r.fps>0);

  if(i==2)for(unsigned clip=0;clip<ranges.size();++clip){
   float lo[3]={100,100,100},hi[3]={-100,-100,-100};
   for(const auto&part:parts)for(size_t v=0;v<part.vertices.size();++v)for(unsigned axis=0;axis<3;++axis){
    const float n=part.walk_positions[(ranges[clip].first*part.vertices.size()+v)*3+axis];lo[axis]=std::min(lo[axis],n);hi[axis]=std::max(hi[axis],n);
   }
   printf("Barkeep clip %u: width %.3f height %.3f depth %.3f feet %.3f\n",clip,hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2],lo[1]);
  }
  printf("Creature %u: %zu meshes, %zu pose bytes, six native clips\n",i,parts.size(),bytes);
 }
}
