#include "vita_npc_battle.h"
#include <cassert>
#include <cstdio>
struct Ground{
 bool blocked=false,walkable=true;unsigned rays=0;
 bool blocks_ray(const float*,const float*,float){++rays;return blocked;}
 bool height_at(float,float,float y,float,float,float&h){h=y;return walkable;}
 bool slide_move(float,float,float,float&,float&){return true;}
};
int main(){
 Ground g;VitaNpcBattleGroup<3,2>b;
 for(auto&a:b.guards){a.position=a.home={0,0,0};a.health=2;a.gun=VitaNpcGun::Rifle;}
 b.guards[1].position=b.guards[1].home={5,0,0};b.guards[2].position=b.guards[2].home={-5,0,0};
 for(auto&a:b.scouts)a.health=0;
 bool patrol=false,idle=false;
 for(uint64_t t=1;t<16000000;t+=33333){assert(b.update(g,t,{100,0,100},false,100).empty());
  patrol|=b.guards[0].walking;idle|=b.guards[0].action==VitaNpcAction::Idle;
 }
 assert(patrol&&idle);
 // Audible contact behind a wall produces investigation, never a shot or omniscient tracking.
 g.blocked=true;b.notify_noise({7,0,0},17000000);
 bool search=false;
 for(uint64_t t=17000000;t<22000000;t+=33333){
  assert(b.update(g,t,{90,0,0},false,100).empty());
  search|=b.guards[0].action==VitaNpcAction::Search;
  assert(b.guards[0].last_known[0]==7);
 }assert(search);
 for(uint64_t t=24000000;t<27000000;t+=33333)assert(b.update(g,t,{90,0,0},false,100).empty());
 assert(!b.guards[0].engaged);
 // Seeing one enemy alerts team mates to the last contact location, including after LOS is lost.
 g.blocked=false;for(uint64_t t=28000000;t<28500000;t+=33333)b.update(g,t,{0,0,15},false,100);
 assert(b.enemy_intel.until>28500000);
 g.blocked=true;b.guards[1].memory_until=0;
 for(uint64_t t=28500000;t<29000000;t+=33333)assert(b.update(g,t,{70,0,70},false,100).empty());
 assert(b.guards[1].action==VitaNpcAction::Search&&b.guards[1].last_known[2]==15);
 // A hit briefly interrupts shooting, triggers retreat and preserves the remembered attack origin.
 g.blocked=false;b.notify_hit(false,0,{0,0,15},30000000);bool retreated=false;
 for(uint64_t t=30000000;t<31000000;t+=33333){
  for(const auto&e:b.update(g,t,{0,0,15},false,100))assert(e.shooter!=0);
  retreated|=b.guards[0].action==VitaNpcAction::Retreat;
 }assert(retreated);
 unsigned shots=0;bool flank=false,reload=false;uint64_t previous=0;bool short_interval=false,long_interval=false;
 for(uint64_t t=32000000;t<60000000;t+=33333){
  const unsigned before=g.rays;
  for(const auto&e:b.update(g,t,{0,0,15},false,100)){
   ++shots;if(e.shooter==0){if(previous){short_interval|=t-previous<700000;long_interval|=t-previous>1000000;}previous=t;}
  }
  for(const auto&a:b.guards){flank|=a.action==VitaNpcAction::Flank;reload|=a.action==VitaNpcAction::Reload;}
  assert(g.rays-before<=2); // One active guard, sight plus at most one cover probe.
 }
 assert(shots>8&&flank&&reload&&short_interval&&long_interval);
 const auto memory=b.guards[0].memory_until,suppressed=b.guards[0].suppressed_until,intel=b.enemy_intel.until;
 b.pause(2000000);assert(b.guards[0].memory_until==memory+2000000&&b.guards[0].suppressed_until==suppressed+2000000&&b.enemy_intel.until==intel+2000000);
 // Friendly fire lane is blocked geometrically, without extra CFORM rays.
 VitaNpcBattleGroup<2,0>lane;lane.guards[0].position=lane.guards[0].home={0,0,0};lane.guards[1].position=lane.guards[1].home={0,0,5};
 lane.guards[0].next_shot=1;lane.cursor=0;
 assert(lane.update(g,1,{0,0,12},false,100).empty());assert(lane.guards[0].action==VitaNpcAction::Flank);
 // Fire cadence follows weapon profiles; a BM16 reloads after its two barrels.
 for(auto gun:{VitaNpcGun::Pistol,VitaNpcGun::Shotgun}){
  VitaNpcBattleGroup<1,0>profile;profile.guards[0].gun=gun;unsigned fired=0;uint64_t prev=0;
  for(uint64_t t=1;t<24000000;t+=33333)for(const auto&e:profile.update(g,t,{0,0,8},false,100)){
   if(prev)assert(t-prev>=800000);prev=t;++fired;
  }assert(fired>2);
 }
 // Invalid floors never move a searching actor.
 g.blocked=true;g.walkable=false;const auto pos=lane.guards[0].position;
 lane.notify_noise({8,0,5},1000000);
 for(uint64_t t=1000000;t<3000000;t+=33333)lane.update(g,t,{80,0,0},false,100);
 assert(lane.guards[0].position==pos);
 puts("NPC tactics: patrol/waits, hearing, bounded memory, shared contact, suppression, roles, bursts, reload, friendly lane, pause and floor safety passed");
}
