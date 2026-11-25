#include "vita_save.cpp"
#include "vita_cform_ground.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <fstream>
int main(int argc,char**argv){
 assert(argc==3);std::filesystem::create_directories(argv[2]);
 FILE*f=fopen(argv[1],"rb");assert(f);VitaCformGround ground;
 const auto reader=[](void*p,void*out,size_t n){return fread(out,1,n,(FILE*)p)==n;};
 assert(ground.load(reader,f,std::filesystem::file_size(argv[1]),32,-264,{},nullptr,true));fclose(f);
 VitaGarbagePopulation pop;assert(pop.restore({},ground)&&pop.ready);
 for(unsigned i=0;i<36;++i){const auto&a=pop.actor(i);
  assert(std::hypot(a.position[0]-vita_garbage_population_spawns[i].position[0],a.position[2]-vita_garbage_population_spawns[i].position[2])<.01f);
  std::cout<<"actor="<<i<<" id="<<vita_garbage_population_spawns[i].original_id<<" floor="<<a.position[1]<<"\n";
 }
 assert(valid_vita_population(pop.state()));
 // Neutral Duty never fires. Bes's raid starts only once help is accepted.
 bool duty_patrol=false;
 for(uint64_t now=1;now<2000000;now+=33333){assert(pop.update(ground,now,{30,.5f,230},100).empty());
  for(const auto&a:pop.duty.guards)duty_patrol|=a.walking;
 }assert(duty_patrol);
 assert(pop.flags==PopulationInitialized);
 pop.flags|=PopulationBesHelp;unsigned shots=0,ally_shots=0;float progress=0;
 const auto before=pop.actor(3).position;
 for(uint64_t now=2000000;now<142000000;now+=33333){
  for(const auto&shot:pop.update(ground,now,{-65,-2.6f,-210},100)){++shots;ally_shots+=shot.shooter<3;}
 }
 for(unsigned i=3;i<11;++i)progress=std::max(progress,std::hypot(pop.actor(i).position[0]-before[0],pop.actor(i).position[2]-before[2]));
 std::cout<<"raid shots="<<shots<<" ally_shots="<<ally_shots<<" advance="<<progress<<" cleared="<<pop.cleared()<<"\n";
 assert(progress>40&&shots&&ally_shots);
 VitaInventory inv;inv.grant_starting_equipment();inv.receive_flash();inv.deliver_flash();
 if(!pop.cleared())assert(!pop.reward(inv));
 for(unsigned i=3;i<11;++i)pop.damage(i,2);pop.bodies();
 const auto money=inv.state().cash;assert(pop.reward(inv));assert(inv.state().cash==money+2000&&!pop.reward(inv));
 auto&body=pop.loot[3];assert(body.kind==1&&!body.empty());
 VitaLootWorld::all_from(body,inv);VitaLootWorld::cash_from(body,inv);assert(body.empty());
 pop.bodies();assert(body.empty()); // No respawning loot.
 VitaSaveState state;state.zone=1;state.story=3;state.health=100;state.inventory=inv.state();
 state.population=pop.state();state.eye={33,2.2f,-278};state.ground=.5f;state.guards.fill(2);
 assert(valid(state)&&write_vita_slot(argv[2],0,state));
 VitaSaveState loaded;assert(read_vita_slot(argv[2],0,loaded));
 assert(loaded.population.flags==state.population.flags&&loaded.population.loot[3].empty());
 for(unsigned i=0;i<36;++i){assert(loaded.population.actors[i].position==state.population.actors[i].position);
  assert(loaded.population.actors[i].health==state.population.actors[i].health);}
 VitaGarbagePopulation resumed;assert(resumed.restore(loaded.population,ground));assert(resumed.cleared()&&!resumed.reward(inv));
 VitaSaveState agroprom,back;assert(change_vita_zone(loaded,vita_zone_exits[2],agroprom));
 assert(change_vita_zone(agroprom,vita_zone_exits[3],back));assert(back.population.flags==state.population.flags);
 // Genuine format 8 layout: erase only the appended population tail and re-checksum.
 auto old=encode(state,1);old.resize(version8_bytes-4);old[4]=8;
 for(unsigned i=0;i<4;++i)old[16+i]=uint8_t(version8_bytes>>(i*8));
 const auto hash=checksum(old);for(unsigned i=0;i<4;++i)old.push_back(uint8_t(hash>>(i*8)));
 VitaSaveState migrated;uint64_t generation=0;
 assert(decode_record(old,migrated,generation)&&migrated.population.flags==0);
 VitaGarbagePopulation seeded;assert(seeded.restore(migrated.population,ground)&&seeded.actor(0).health==100);
 auto bad=state;bad.population.actors[3].health=3;assert(!valid(bad));
 bad=state;bad.population.actors[31].position[0]=INFINITY;assert(!valid(bad));
 bad=state;bad.population.flags=0;assert(!valid(bad));
 bad=state;bad.population.loot[3].items[23]=1;assert(!valid(bad));
 std::cout<<"Population placement, raid, one-time reward/loot, v9 roundtrip, v8 migration and invalid records passed\n";
}
