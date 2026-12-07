
#include "vita_save.cpp"
#include "vita_cform_ground.h"
#include <filesystem>
#include <cassert>
#include <cstdio>
struct Flat{
 bool blocks_ray(const float*,const float*,float){return false;}
 bool height_at(float,float,float y,float,float,float&out){out=y;return true;}
 void slide_move(float,float,float&,float&,float&){}
};
int main(int argc,char**argv){
 assert(argc==4);setvbuf(stdout,nullptr,_IONBF,0);unsigned count=0;
 VitaSaveState legacy;assert(read_vita_save(argv[2],legacy));
 auto record=encode(legacy,1);assert(record.size()==43824);
 for(unsigned zone:{0u,2u,3u,4u}){
  auto path=std::filesystem::path(argv[1])/"levels"/vita_campaign_zones[zone].directory/"level.cform";
  FILE*f=fopen(path.c_str(),"rb");assert(f);VitaCformGround ground;
  assert(ground.load([](void*c,void*b,size_t n){return fread(b,1,n,(FILE*)c)==n;},f,std::filesystem::file_size(path),0,0,{},nullptr,true));fclose(f);
  VitaRegionalPopulation population;const bool ok=population.restore(zone,{},ground);
  if(!ok)for(unsigned i=0;i<vita_region_slots;++i){const auto&spawn=vita_region_spawns[zone][i];if(!spawn.id)continue;
   float y=spawn.position[1];const auto&p=spawn.position;
   bool found=ground.height_at(p[0],p[2],y,.85f,1.3f,y);printf("candidate %u id%u floor%d at %.3f %.3f %.3f\n",zone,spawn.id,found,p[0],p[1],p[2]);}
  assert(ok);
  for(unsigned i=0;i<vita_region_slots;++i)if(vita_region_spawns[zone][i].id)++count;
  assert(valid_vita_region(population.state(),zone));
  const unsigned victim=zone==4?0:0;
  assert(population.damage(victim,100,100000,{0,0,0}));population.bodies();
  assert(population.loot[victim].kind==1&&population.loot[victim].items[13]);
  legacy.regions[zone]=population.state();
  printf("Zone %u: original population grounded, body and state valid\n",zone);
 }
 assert(count==45);std::filesystem::create_directories(argv[3]);
 assert(write_vita_slot(argv[3],2,legacy));VitaSaveState loaded;
 assert(read_vita_slot(argv[3],2,loaded));
 for(unsigned zone:{0u,2u,3u,4u})assert(!loaded.regions[zone].actors[0].health&&loaded.regions[zone].loot[0].items[13]);
 Flat g;VitaRegionalPopulation fight;VitaRegionState s;s.flags=1;s.actors[0]={100,{2,0,0}};s.actors[12]={100,{0,0,0}};
 assert(fight.restore(2,s,g));unsigned ally_shots=0,enemy_shots=0;
 for(uint64_t now=100000;now<60000000;now+=33000)for(const auto&e:fight.update(g,now,{0,0,10},100)){
  if(e.shooter>=12)++ally_shots;else++enemy_shots;
 }
 assert(ally_shots&&enemy_shots&&(fight.flags&8)&&!fight.actor(0).health);
 VitaRegionalPopulation bar;assert(bar.restore(4,{},g));
 for(uint64_t now=100000;now<10000000;now+=33000)assert(bar.update(g,now,vita_region_spawns[4][0].position,100).empty());
 bar.damage(0,1,10000000,vita_region_spawns[4][0].position);assert(bar.flags&2);
 printf("45 original actors, v10 migration/v11 roundtrip, bodies, peaceful Bar and cooperative battle (%u allied / %u enemy shots) passed\n",ally_shots,enemy_shots);
}
