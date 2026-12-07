#pragma once
#include "vita_campaign.h"
#include "vita_npc_battle.h"
#include "vita_loot_trade.h"
constexpr unsigned vita_region_slots=18;
struct VitaRegionSpawn{std::array<float,3>position;unsigned model,weapon,id;};
inline constexpr std::array<std::array<VitaRegionSpawn,vita_region_slots>,vita_zone_count>vita_region_spawns={{
 {{
 {{53.62934875f,1.71052706f,176.66555786f},0,0,164}, // esc_bridge_soldier1
 {{53.53935623f,1.52842116f,178.03099060f},0,0,165}, // esc_bridge_soldier2
 {{54.58638000f,0.96444613f,178.90379333f},0,0,166}, // esc_bridge_soldier3
 {{55.22106934f,0.98728222f,177.68370056f},0,0,167}, // esc_bridge_soldier4
 {{54.94099045f,1.28171360f,176.51028442f},0,0,168}, // esc_bridge_soldier5
 {{53.30116653f,1.46020055f,179.00344849f},0,0,570}, // esc_bridge_soldier1_0000
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{-209.06736755f,-19.75120163f,-132.08311462f},1,1,93}, // esc_lager1
 {{-207.54530334f,-20.13275528f,-143.41960144f},1,1,94}, // esc_lager2
 {{-208.51327515f,-20.19649696f,-142.83647156f},1,1,95}, // esc_lager3
 {{-170.02636719f,-19.92127991f,-147.18316650f},1,1,96}, // esc_lager4
 {{-195.81866455f,-20.10785103f,-147.07812500f},1,1,98}, // esc_lager6
 {{-225.60433960f,-20.22160721f,-147.09762573f},1,1,99}, // esc_lager7
 }},
 {{
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 }},
 {{
 {{-193.39775085f,0.00000000f,-126.01968384f},0,0,1633}, // agr_stalker
 {{-150.17115784f,-0.20019946f,-142.57102966f},0,0,1634}, // agr_stalker_0006
 {{-113.21424103f,0.00000000f,-196.69717407f},0,0,1635}, // agr_stalker_0007
 {{-185.03646851f,0.00000000f,-128.56506348f},0,0,1636}, // agr_stalker_0008
 {{-112.73363495f,-0.00020218f,-147.62026978f},0,0,1637}, // agr_stalker_0009
 {{-133.89732361f,0.00000000f,-145.33796692f},0,0,1638}, // agr_stalker_0010
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{77.38729858f,-0.00056287f,31.36835289f},1,0,1597}, // agr_factory_defence_stalker5_0000
 {{66.67234802f,0.00000000f,38.18653488f},1,0,1598}, // agr_factory_defence_stalker5_0001
 {{83.21520233f,-0.00415889f,35.45352173f},1,0,1599}, // agr_factory_defence_stalker5_0002
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 }},
 {{
 {{-52.20141220f,-6.52391148f,12.19000053f},3,0,1911}, // kat_bandit_0005
 {{-70.34036255f,-4.01451302f,-134.10716248f},0,0,1912}, // kat_soldier_0006
 {{-70.06974792f,-4.01451540f,-133.15420532f},0,0,1913}, // kat_soldier_0007
 {{-69.09527588f,-4.01441669f,-133.98951721f},0,0,1914}, // kat_soldier_0008
 {{-70.81890869f,-3.96709776f,-132.79541016f},0,0,1915}, // kat_soldier_0009
 {{-69.45087433f,-4.01449537f,-131.87789917f},0,0,1916}, // kat_soldier_0010
 {{-70.44155121f,-3.94728374f,-132.26232910f},0,0,1917}, // kat_soldier_0011
 {{-68.59128571f,-4.01441669f,-133.37936401f},0,0,1918}, // kat_soldier_0012
 {{-68.34723663f,-4.01441669f,-132.39428711f},0,0,1919}, // kat_soldier_0013
 {{-97.39059448f,-16.46468544f,-79.01398468f},0,0,1991}, // kat_soldier_0000
 {{-86.60282898f,-16.46468544f,-43.12125015f},0,0,1992}, // kat_soldier_0001
 {{-87.86309052f,-16.46080017f,-75.13500214f},0,0,1993}, // kat_soldier_0002
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 }},
 {{
 {{221.13084412f,-0.01001775f,-8.31842518f},2,0,3427}, // bar_zastava_guard_1
 {{229.75827026f,-0.01001674f,0.70032072f},2,0,3428}, // bar_zastava_guard_2
 {{222.95909119f,-0.01001758f,1.58634198f},2,0,3429}, // bar_zastava_guard_3
 {{227.85755920f,-0.01001784f,-2.56606030f},2,0,3430}, // bar_zastava_commander_1
 {{86.85001373f,-0.00002319f,139.51283264f},2,0,3431}, // bar_zastava_2_square_1_guard_4
 {{82.38505554f,0.00001764f,148.25904846f},2,0,3432}, // bar_zastava_2_square_1_guard_2
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{0,0,0},0,0,0},
 {{133.67982483f,-4.82401657f,29.43797112f},1,0,3330}, // bar_bar_visitors_2_1
 {{131.66215515f,-4.82401657f,28.11235237f},1,0,3331}, // bar_bar_visitors_1_2
 {{129.89543152f,-4.84401608f,28.12115097f},1,0,3332}, // bar_bar_visitor_hunter
 {{145.07496643f,-0.00002503f,39.17311096f},1,0,3390}, // bar_bar_stalker
 {{130.32313538f,-0.00002861f,56.63352203f},1,0,3402}, // bar_visitor_2
 {{128.44749451f,-0.00002670f,57.85046005f},1,0,3406}, // bar_visitor_7
 }}
}};
struct VitaRegionActor{unsigned health=0;std::array<float,3>position{};};
struct VitaRegionState{
 unsigned flags=0; // initialized, player attacked allies, combat event seen, event completed
 std::array<VitaRegionActor,vita_region_slots>actors{};
 std::array<VitaLootContainer,vita_region_slots>loot{};
};
inline bool valid_vita_region(const VitaRegionState&s,unsigned zone){
 if(zone>=vita_zone_count||s.flags>15||(!(s.flags&1)&&s.flags))return false;
 for(unsigned i=0;i<vita_region_slots;++i){
  const auto&a=s.actors[i];const auto&c=s.loot[i];
  if(a.health>100||c.kind>1||c.cash>100000||(a.health&&c.kind))return false;
  if(!vita_region_spawns[zone][i].id&&(a.health||c.kind))return false;
  if(!(s.flags&1)&&(a.health||c.kind||a.position!=std::array<float,3>{}))return false;
  for(float n:a.position)if(!std::isfinite(n)||std::abs(n)>=2000)return false;
  for(unsigned j=0;j<vita_item_count;++j)if(c.items[j]>VitaInventory::limit(VitaInventoryItem(j)))return false;
  if(c.items[2]||c.items[3]||c.items[23]||c.items[24]||(!c.kind&&!c.empty()))return false;
 }return true;
}
class VitaRegionalPopulation{
public:
 VitaNpcBattleGroup<12,6>battle;
 std::array<VitaLootContainer,vita_region_slots>loot{};
 unsigned zone=0,flags=0;bool ready=false;uint64_t next_update=0,clock=0;
 VitaNpcAgent&actor(unsigned i){return i<12?battle.guards[i]:battle.scouts[i-12];}
 const VitaNpcAgent&actor(unsigned i)const{return const_cast<VitaRegionalPopulation*>(this)->actor(i);}
 bool friendly(unsigned i)const{return zone==4||i>=12;}
 bool peaceful(unsigned i)const{return friendly(i)&&!(flags&2);}
 template<class Ground>bool restore(unsigned z,const VitaRegionState&s,Ground&g){
  if(!valid_vita_region(s,z))return false;zone=z;flags=s.flags|1;loot=s.loot;
  for(unsigned i=0;i<vita_region_slots;++i){
   const auto&spawn=vita_region_spawns[z][i];auto&a=actor(i);a={};
   if(!spawn.id) {a.health=0;continue;}
   a.position=(s.flags&1)?s.actors[i].position:spawn.position;a.health=(s.flags&1)?s.actors[i].health:100;
   float y=a.position[1];
   if(!g.height_at(a.position[0],a.position[2],y,.85f,1.3f,y))return false;
   a.position[1]=y;a.home=a.position;a.gun=spawn.weapon?VitaNpcGun::Shotgun:VitaNpcGun::Rifle;
  }
  ready=true;return true;
 }
 VitaRegionState state()const{
  VitaRegionState s;s.flags=flags;s.loot=loot;
  for(unsigned i=0;i<vita_region_slots;++i){s.actors[i].health=actor(i).health;s.actors[i].position=actor(i).position;}
  return s;
 }
 bool damage(unsigned i,unsigned n,uint64_t now,const std::array<float,3>&source){
  if(!ready||i>=vita_region_slots||!actor(i).health||!n)return false;
  flags|=4;if(friendly(i))flags|=2;
  battle.notify_hit(i>=12,i>=12?i-12:i,source,now);
  auto&a=actor(i);a.health-=std::min(n,a.health);
  return a.health==0;
 }
 void bodies(){
  if(ready&&zone!=4&&(flags&4)&&std::all_of(battle.guards.begin(),battle.guards.end(),[](const auto&a){return !a.health;}))flags|=8;
  for(unsigned i=0;i<vita_region_slots;++i)if(vita_region_spawns[zone][i].id&&!actor(i).health&&!loot[i].kind){
   auto&c=loot[i];c.kind=1;c.position=actor(i).position;c.cash=35+(i%4)*15;
   c.items[5]=1;c.items[6]=1;
   if(vita_region_spawns[zone][i].weapon){c.items[12]=1;c.items[14]=10;}else{c.items[13]=1;c.items[16]=30;}
  }
 }
 void pause(uint64_t d){battle.pause(d);if(next_update)next_update+=d;if(clock)clock+=d;}
 struct Shot{unsigned shooter;int target;unsigned damage;};
 template<class Ground>std::vector<Shot>update(Ground&g,uint64_t now,const std::array<float,3>&player,unsigned health,bool enabled=true){
  std::vector<Shot>shots;if(!ready)return shots;if(!enabled){if(clock&&now>clock)pause(now-clock);clock=now;return shots;}clock=now;if(now<next_update)return shots;next_update=now+25000;
  bool near=false;for(unsigned i=0;i<vita_region_slots;++i)
   near|=actor(i).health&&std::hypot(actor(i).position[0]-player[0],actor(i).position[2]-player[2])<55.f;
  if(!near)return shots;
  for(const auto&e:battle.update(g,now,player,zone!=4,zone==4&&!(flags&2)?0:health,true,zone!=0)){
   const unsigned shooter=e.ally?12+e.shooter:e.shooter;
   const int target=e.target<0?-1:int(e.ally?e.target:12+e.target);
   const unsigned damage=e.ally?e.damage*35:e.damage;
   if(target>=0){auto&a=actor(unsigned(target));a.health-=std::min(a.health,damage);}
   shots.push_back({shooter,target,damage});flags|=4;
  }

  if((flags&2)&&zone!=4){
   const unsigned i=12+battle.cursor%6;auto&a=actor(i);
   const float dx=player[0]-a.position[0],dy=player[1]-a.position[1],dz=player[2]-a.position[2];
   const float n=std::sqrt(dx*dx+dy*dy+dz*dz),origin[]={a.position[0],a.position[1]+1.4f,a.position[2]},ray[]={dx/std::max(.01f,n),dy/std::max(.01f,n),dz/std::max(.01f,n)};
   if(a.health&&health&&a.target<0&&n<22.f&&n>.5f&&now>=a.next_shot&&!g.blocks_ray(origin,ray,std::max(0.f,n-.2f))){
    a.yaw=-std::atan2(dx,dz);a.shot_time=now;a.next_shot=now+1200000;a.action=VitaNpcAction::Fire;
    shots.push_back({i,-1,5});flags|=4;
   }
  }
  // Visitors remain calm; after an attack the armed guards retaliate, not the patrons.
  if((flags&4)&&zone!=4&&std::all_of(battle.guards.begin(),battle.guards.end(),[](const auto&a){return !a.health;}))flags|=8;
  bodies();return shots;
 }
};
