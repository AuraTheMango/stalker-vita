#pragma once
#include "vita_npc_battle.h"
#include "vita_loot_trade.h"
constexpr unsigned vita_garbage_population_count=36;
struct VitaPopulationSpawn{std::array<float,3> position;unsigned model,weapon,original_id;};
inline constexpr std::array<VitaPopulationSpawn,vita_garbage_population_count> vita_garbage_population_spawns={{
 {{-62.98963547f,-2.58442450f,-213.14491272f},0,0,982}, // gar_hellcar
 {{-62.38400269f,-2.54292870f,-214.99636841f},1,0,983}, // gar_hellcar_group_1
 {{-102.86593628f,-2.59999990f,-203.54487610f},2,0,984}, // gar_hellcar_group_2
 {{-182.45216370f,-3.92666841f,-156.93696594f},3,0,890}, // gar_bandit_agr_5
 {{-181.80340576f,-4.27385807f,-153.75547791f},3,0,891}, // gar_bandit_agr_6
 {{-178.98690796f,-3.92037129f,-156.16860962f},3,0,892}, // gar_bandit_agr_7
 {{-178.92198181f,-4.07721519f,-154.79960632f},3,0,893}, // gar_bandit_agr_8
 {{-180.10888672f,-3.85033488f,-157.14183044f},3,0,894}, // gar_bandit_agr_9
 {{-179.80158997f,-4.07820272f,-154.95455933f},3,0,896}, // gar_bandit_agr_11
 {{-181.44306946f,-3.99453235f,-155.98847961f},3,0,949}, // gar_bandit_agr_12
 {{-180.58215332f,-4.28272533f,-153.45820618f},3,0,950}, // gar_bandit_agr_13
 {{-227.04277039f,-7.72381353f,-143.50123596f},3,0,886}, // gar_bandit_agr_1
 {{-227.57098389f,-7.82783413f,-142.01568604f},3,0,887}, // gar_bandit_agr_2
 {{-226.72143555f,-8.00365448f,-140.67721558f},3,0,888}, // gar_bandit_agr_3
 {{-226.06855774f,-7.90459681f,-141.85983276f},3,0,889}, // gar_bandit_agr_4
 {{-224.00070190f,-7.79949665f,-142.65069580f},3,0,895}, // gar_bandit_agr_10
 {{-180.76058960f,-0.28059900f,-3.66055012f},3,0,985}, // gar_bandit_post_1
 {{-186.82144165f,0.40000010f,20.12930489f},3,0,986}, // gar_bandit_post_3
 {{-180.76058960f,-0.30105284f,-4.66013241f},3,0,987}, // gar_bandit_post_4
 {{-186.07392883f,0.39999986f,25.35190964f},3,0,988}, // gar_bandit_post_2
 {{-181.86058044f,-0.29028568f,-4.16035128f},3,0,989}, // gar_bandit_post_5
 {{-181.76060486f,-0.26988095f,-3.16076946f},3,0,990}, // gar_bandit_post_6
 {{-188.16247559f,0.40000010f,24.30632401f},3,0,991}, // gar_bandit_post_7
 {{74.11527252f,0.39999962f,-145.86590576f},3,0,878}, // gar_bandit_stroyka1
 {{75.89310455f,0.39999962f,-147.27389526f},3,0,945}, // gar_bandit_stroyka2
 {{76.42212677f,0.39999866f,-145.79023743f},3,0,946}, // gar_bandit_stroyka3
 {{75.37738037f,0.39999962f,-146.28463745f},3,0,947}, // gar_bandit_stroyka4
 {{75.43043518f,0.39999962f,-144.81147766f},3,0,948}, // gar_bandit_stroyka5
 {{41.46301651f,0.40549725f,225.60383606f},4,0,897}, // gar_dolg_blokpost_1
 {{45.18041229f,0.40000153f,212.54792786f},4,0,898}, // gar_dolg_blokpost_2
 {{39.15332794f,0.44394684f,207.78054810f},4,0,899}, // gar_dolg_blokpost_3
 {{29.22518539f,0.48844528f,233.35968018f},5,1,900}, // gar_dolg_blokpost_4
 {{28.34379578f,0.39999962f,208.73692322f},4,0,901}, // gar_dolg_blokpost_5
 {{28.09381294f,0.47685799f,235.00177002f},4,0,902}, // gar_dolg_blokpost_6
 {{50.57909775f,0.40151501f,226.49690247f},4,0,903}, // gar_dolg_blokpost_7
 {{28.09460640f,0.49338129f,232.30213928f},4,0,904}, // gar_dolg_blokpost_8
}};
enum VitaPopulationFlags:unsigned {PopulationInitialized=1,PopulationBesHelp=2,PopulationRewarded=4,PopulationDutyTalked=8,PopulationDutyHostile=16};
struct VitaPopulationSavedActor{unsigned health=0;std::array<float,3>position{};};
struct VitaGarbagePopulationState{
 unsigned flags=0;
 std::array<VitaPopulationSavedActor,vita_garbage_population_count> actors{};
 std::array<VitaLootContainer,vita_garbage_population_count> loot{};
};
inline bool valid_vita_population(const VitaGarbagePopulationState&s){
 if(s.flags>31)return false;
 if(!(s.flags&PopulationInitialized)&&s.flags)return false;
 for(unsigned i=0;i<vita_garbage_population_count;++i){
  const auto&a=s.actors[i];const auto&c=s.loot[i];
  if(!(s.flags&PopulationInitialized)&&(a.health||a.position!=std::array<float,3>{}||c.kind))return false;
  if(a.health>(i<3||i>=28?100u:2u)||c.kind>1||c.cash>100000||(c.kind&&a.health))return false;
  for(float p:a.position)if(!std::isfinite(p)||std::abs(p)>=2000)return false;
  for(float p:c.position)if(!std::isfinite(p)||std::abs(p)>=2000)return false;
  for(unsigned j=0;j<vita_item_count;++j)if(c.items[j]>VitaInventory::limit(static_cast<VitaInventoryItem>(j)))return false;
  if(c.items[2]||c.items[3]||c.items[23]||(!c.kind&&!c.empty()))return false;
 }
 if((s.flags&PopulationRewarded)&&std::any_of(s.actors.begin()+3,s.actors.begin()+11,[](const auto&a){return a.health!=0;}))return false;
 return true;
}
class VitaGarbagePopulation{
public:
 VitaNpcBattleGroup<8,3> bes;
 VitaNpcBattleGroup<5,0> camp,construction;
 VitaNpcBattleGroup<7,0> blockade;
 VitaNpcBattleGroup<8,0> duty;
 std::array<VitaLootContainer,vita_garbage_population_count> loot{};
 unsigned flags=0;bool ready=false;
 uint64_t next_update=0;unsigned cursor=0,group_cursor=0;
 std::array<uint64_t,8> march_time{};std::array<unsigned,8> route_point{};
 VitaNpcAgent&actor(unsigned i){
  if(i<3)return bes.scouts[i];if(i<11)return bes.guards[i-3];
  if(i<16)return camp.guards[i-11];if(i<23)return blockade.guards[i-16];
  if(i<28)return construction.guards[i-23];return duty.guards[i-28];
 }
 const VitaNpcAgent&actor(unsigned i)const{return const_cast<VitaGarbagePopulation*>(this)->actor(i);}
 bool friendly(unsigned i)const{return i<3||(i>=28&&!(flags&PopulationDutyHostile));}
 bool cleared()const{return std::all_of(bes.guards.begin(),bes.guards.end(),[](const auto&a){return a.health==0;});}
 bool reward(VitaInventory&inventory){
  if(!ready||!cleared()||(flags&PopulationRewarded)||!actor(0).health||!inventory.give_money(2000))return false;
  flags|=PopulationRewarded;return true;
 }
 void damage(unsigned i,unsigned amount){
  if(i>=vita_garbage_population_count||!amount)return;
  auto&a=actor(i);a.health-=std::min(a.health,amount);
  if(i==0)a.health=std::max(1u,a.health);
  if(i>=28)flags|=PopulationDutyHostile;
  if(i>=3&&i<11)flags|=PopulationBesHelp;
 }
 void notify_noise(const std::array<float,3>&point,uint64_t now,float radius=35.f){
  if(!ready)return;
  if(flags&PopulationBesHelp)bes.notify_noise(point,now,radius);
  camp.notify_noise(point,now,radius);blockade.notify_noise(point,now,radius);construction.notify_noise(point,now,radius);
  if(flags&PopulationDutyHostile)duty.notify_noise(point,now,radius);
 }
 void notify_hit(unsigned i,const std::array<float,3>&source,uint64_t now){
  if(i<3)bes.notify_hit(true,i,source,now);else if(i<11)bes.notify_hit(false,i-3,source,now);
  else if(i<16)camp.notify_hit(false,i-11,source,now);else if(i<23)blockade.notify_hit(false,i-16,source,now);
  else if(i<28)construction.notify_hit(false,i-23,source,now);else if(i<36)duty.notify_hit(false,i-28,source,now);
 }
 void pause(uint64_t d){bes.pause(d);camp.pause(d);blockade.pause(d);construction.pause(d);duty.pause(d);if(next_update)next_update+=d;
  for(auto&t:march_time)if(t)t+=d;}
 template<class Ground> bool restore(const VitaGarbagePopulationState&s,Ground&g){
  if(!valid_vita_population(s))return false;
  flags=s.flags|PopulationInitialized;loot=s.loot;
  for(unsigned i=0;i<vita_garbage_population_count;++i){
   auto&a=actor(i);a={};a.gun=vita_garbage_population_spawns[i].weapon==1?VitaNpcGun::Shotgun:VitaNpcGun::Rifle;a.position=(s.flags&PopulationInitialized)?s.actors[i].position:vita_garbage_population_spawns[i].position;
   float y=a.position[1];if(!g.height_at(a.position[0],a.position[2],y,.9f,1.5f,y))return false;
   a.position[1]=y;a.home=a.position;a.health=(s.flags&PopulationInitialized)?s.actors[i].health:(i<3||i>=28?100u:2u);
   a.yaw=i<3?1.5707963f:i>=28?3.14159265f:-1.5707963f;
  }
  // Rejoin the forward branch nearest the saved position; never teleport an active raid.
  for(unsigned i=0;i<8;++i){unsigned nearest=0;float best=1e9;
   const auto&route=raid_routes[i%2];for(unsigned j=0;j<route.size();++j){float d=std::hypot(actor(3+i).position[0]-route[j][0],actor(3+i).position[2]-route[j][2]);if(d<best){best=d;nearest=j;}}
   route_point[i]=nearest;
  }
  ready=true;return true;
 }
 VitaGarbagePopulationState state()const{
  VitaGarbagePopulationState s;s.flags=flags;s.loot=loot;
  for(unsigned i=0;i<vita_garbage_population_count;++i){s.actors[i].health=actor(i).health;s.actors[i].position=actor(i).position;}
  return s;
 }
 void bodies(){
  for(unsigned i=0;i<vita_garbage_population_count;++i)if(!actor(i).health&&!loot[i].kind){
   auto&c=loot[i];c.kind=1;c.position=actor(i).position;c.cash=35+(i%4)*15;c.items[5]=1;c.items[i%2?6:8]=1;
   if(vita_garbage_population_spawns[i].weapon==1){c.items[12]=1;c.items[14]=10;}
   else{c.items[13]=1;c.items[16]=30;}
  }
 }
 struct Shot{unsigned shooter;int target;unsigned damage;};
 template<class Ground> std::vector<Shot> update(Ground&g,uint64_t now,const std::array<float,3>&player,unsigned health){
  if(!ready||now<next_update)return {};next_update=now+25000;
  int chosen=-1;const unsigned starts[]={0,11,16,23,28},ends[]={11,16,23,28,36};
  for(unsigned n=0;n<5&&chosen<0;++n){unsigned group=(group_cursor+n)%5;
   for(unsigned i=starts[group];i<ends[group];++i)if(actor(i).health&&std::hypot(actor(i).position[0]-player[0],actor(i).position[2]-player[2])<60.f){chosen=int(group);break;}
  }
  if(chosen>=0)group_cursor=(unsigned(chosen)+1)%5;
  std::vector<Shot>result;if(chosen<0)return result;
  const auto process=[&](auto&battle,unsigned guard_start,unsigned ally_start,bool allies,bool patrol){
   for(const auto&e:battle.update(g,now,player,allies,health,patrol,allies)){
    unsigned shooter=e.ally?ally_start+e.shooter:guard_start+e.shooter;
    int target=e.target<0?-1:int(e.ally?guard_start+e.target:ally_start+e.target);
    if(target>=0)damage(unsigned(target),e.damage);
    result.push_back({shooter,target,e.damage});
   }
  };
  if(chosen==0){
   if(!(flags&PopulationBesHelp))return result;
   unsigned i=cursor++%8;auto&a=bes.guards[i];bool marched=false;
   if(a.health&&!a.engaged){const auto&route=raid_routes[i%2];auto&point=route_point[i];
    if(point<route.size()){
     const auto&t=route[point];float dx=t[0]-a.position[0],dz=t[2]-a.position[2],len=std::hypot(dx,dz);
     if(len<1.2f)++point;
     else{const float dt=march_time[i]?std::min(.3f,float(now-march_time[i])/1e6f):.2f;
      float x=a.position[0]+dx/len*1.7f*dt,z=a.position[2]+dz/len*1.7f*dt,y=a.position[1];bool contact=false;
      if(g.walk_move(a.position[0],a.position[2],y,x,y,z,contact,nullptr)){
       marched=std::hypot(x-a.position[0],z-a.position[2])>.01f;a.walking=marched;a.position={x,y,z};a.home=a.position;a.yaw=-std::atan2(dx,dz);
      }
     }
    }
    march_time[i]=now;
   }
   process(bes,3,0,true,false);
   if(marched&&!a.engaged)a.walking=true;
  }else if(chosen==1)process(camp,11,0,false,true);
  else if(chosen==2)process(blockade,16,0,false,true);
  else if(chosen==3)process(construction,23,0,false,true);
  else if(flags&PopulationDutyHostile)process(duty,28,0,false,true);
  else (void)duty.update(g,now,player,false,0,true); // Neutral checkpoint patrol: the player is never a target.
  bodies();return result;
 }
private:
 // Directed branches of gar_bandit_agr_raid_walk2 in the original level.game.
 inline static constexpr std::array<std::array<std::array<float,3>,5>,2> raid_routes={{
  {{{-181.794f,-4.5259f,-169.6509f},{-161.3633f,-1.2683f,-187.0833f},{-146.0824f,.2717f,-198.8314f},{-117.4181f,-2.6f,-212.0108f},{-90.0633f,-2.6f,-206.0806f}}},
  {{{-181.794f,-4.5259f,-169.6509f},{-161.3633f,-1.2683f,-187.0833f},{-146.0824f,.2717f,-198.8314f},{-119.2708f,-2.6f,-198.1776f},{-89.1741f,-2.6f,-206.5662f}}}
 }};
};
