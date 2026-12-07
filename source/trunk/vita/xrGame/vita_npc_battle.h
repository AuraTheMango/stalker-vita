#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

enum class VitaNpcGun { Pistol, Rifle, Shotgun };
enum class VitaNpcAction { Idle, Patrol, Search, Advance, Flank, Fire, Retreat, Reload };
struct VitaNpcAgent {
 std::array<float,3> position{},home{};
 unsigned health=100,shots=0;int target=-1;
 bool walking=false,engaged=false;float yaw=0;
 uint64_t next_shot=0,shot_time=0,reload_until=0,last_update=0;
 // Transient tactical state: never changes the on-disk save layout.
 VitaNpcAction action=VitaNpcAction::Idle;
 VitaNpcGun gun=VitaNpcGun::Pistol;
 std::array<float,3> last_known{},cover{};
 uint64_t memory_until=0,suppressed_until=0,patrol_wait=0,next_cover=0;
 unsigned observed_health=0,patrol_point=0,burst=0;
 bool cover_valid=false;
};
struct VitaNpcShot {bool ally;unsigned shooter;int target;unsigned damage;float distance;};
template<size_t GuardCount=6,size_t ScoutCount=3> class VitaNpcBattleGroup {
public:
 std::array<VitaNpcAgent,GuardCount>guards{};
 std::array<VitaNpcAgent,ScoutCount>scouts{};
 uint64_t next_tick=0;unsigned cursor=0;bool active=false;
 struct Intel {std::array<float,3>point{};uint64_t until=0;};
 Intel enemy_intel,ally_intel;

 void notify_noise(const std::array<float,3>&point,uint64_t now,float radius=35.f){
  for(auto&a:guards)if(a.health&&std::hypot(a.position[0]-point[0],a.position[2]-point[2])<=radius){
   a.last_known=point;a.memory_until=now+6000000;a.patrol_wait=0;
  }
 }
 void notify_hit(bool ally,unsigned i,const std::array<float,3>&source,uint64_t now){
  if(ally?i>=ScoutCount:i>=GuardCount)return;
  auto&a=ally?scouts[i]:guards[i];
  a.last_known=source;a.memory_until=now+8000000;a.suppressed_until=now+1200000;
  a.next_cover=0;a.cover_valid=false;
  (ally?ally_intel:enemy_intel)={source,now+6000000};
 }
 void pause(uint64_t d){
  if(next_tick)next_tick+=d;
  if(enemy_intel.until)enemy_intel.until+=d;if(ally_intel.until)ally_intel.until+=d;
  const auto bank=[&](auto&agents){for(auto&a:agents)
   for(auto*t:{&a.next_shot,&a.shot_time,&a.reload_until,&a.last_update,&a.memory_until,
     &a.suppressed_until,&a.patrol_wait,&a.next_cover})if(*t)*t+=d;};
  bank(guards);bank(scouts);
 }
 template<class Ground>std::vector<VitaNpcShot>update(Ground&ground,uint64_t now,
  const std::array<float,3>&player,bool group,unsigned player_health,bool patrol=true,bool rifles=false){
  std::vector<VitaNpcShot>events;if(now<next_tick)return events;
  next_tick=now+25000;
  const unsigned turn=cursor++%std::max(size_t(1),std::max(GuardCount,ScoutCount*2));
  float dt=.2f;
  const auto distance=[](const auto&a,const auto&b){return std::hypot(a[0]-b[0],a[2]-b[2]);};
  const auto sight=[&](const auto&a,const auto&b,float range){
   const float origin[]={a[0],a[1]+1.45f,a[2]},dx=b[0]-a[0],dy=b[1]+1.2f-origin[1],dz=b[2]-a[2];
   const float d=std::sqrt(dx*dx+dy*dy+dz*dz);if(d<.5f||d>range)return false;
   const float ray[]={dx/d,dy/d,dz/d};return !ground.blocks_ray(origin,ray,d-.2f);
  };
  const auto move=[&](VitaNpcAgent&a,float dx,float dz,float speed){
   const float len=std::hypot(dx,dz);if(len<.05f)return;
   float x=a.position[0]+dx/len*speed*dt,z=a.position[2]+dz/len*speed*dt,y=a.position[1];
   ground.slide_move(a.position[0],a.position[2],y,x,z);
   if(std::hypot(x-a.home[0],z-a.home[2])<(a.gun==VitaNpcGun::Shotgun?20.f:24.f)&&ground.height_at(x,z,y,.45f,.65f,y)){
    a.walking=std::hypot(x-a.position[0],z-a.position[2])>.012f;
    if(a.walking){a.yaw=-std::atan2(x-a.position[0],z-a.position[2]);a.position={x,y,z};}
   }
  };
  const auto begin=[&](VitaNpcAgent&a){
   a.walking=false;a.target=-1;a.action=VitaNpcAction::Idle;
   dt=a.last_update?std::min(.3f,float(now-a.last_update)/1e6f):.2f;a.last_update=now;
   if(a.observed_health&&a.health<a.observed_health){a.suppressed_until=now+1200000;a.next_cover=0;}
   a.observed_health=a.health;
  };
  const auto remember=[&](VitaNpcAgent&a,Intel&intel,const auto&point){
   a.last_known=point;a.memory_until=now+5000000;intel={point,now+4000000};
   a.engaged=active=true;
  };
  const auto search=[&](VitaNpcAgent&a,const Intel&intel,unsigned i,bool can_patrol){
   if(a.memory_until<=now&&intel.until>now&&distance(a.position,intel.point)<28.f){
    a.last_known=intel.point;a.memory_until=intel.until; // Shared last contact, never knowledge of a hidden live target.
   }
   if(a.memory_until>now){
    a.engaged=true;a.action=VitaNpcAction::Search;
    if(distance(a.position,a.last_known)>1.8f)move(a,a.last_known[0]-a.position[0],a.last_known[2]-a.position[2],.95f);
    else a.yaw+=dt*((i&1)?-.55f:.55f);
    return;
   }
   a.engaged=false;if(!can_patrol)return;
   a.action=VitaNpcAction::Patrol;
   if(now<a.patrol_wait){a.action=VitaNpcAction::Idle;return;}
   static constexpr float points[][2]={{1,0},{0,1},{-1,0},{0,-1}};
   const unsigned p=(a.patrol_point+i)%4;const float radius=2.f+float(i%3)*.7f;
   const float x=a.home[0]+points[p][0]*radius,z=a.home[2]+points[p][1]*radius;
   if(std::hypot(x-a.position[0],z-a.position[2])<.35f){
    ++a.patrol_point;a.patrol_wait=now+1000000+(i%3)*650000;
   }else{
    move(a,x-a.position[0],z-a.position[2],.65f);
    if(!a.walking){++a.patrol_point;a.patrol_wait=now+700000;}
   }
  };
  const auto blocked_by_friend=[&](const VitaNpcAgent&a,const auto&target,const auto&friends){
   const float dx=target[0]-a.position[0],dz=target[2]-a.position[2],len=dx*dx+dz*dz;
   if(len<1)return false;
   for(const auto&f:friends){if(&f==&a||!f.health||std::abs(f.position[1]-a.position[1])>1.5f)continue;
    const float t=((f.position[0]-a.position[0])*dx+(f.position[2]-a.position[2])*dz)/len;
    if(t<=0.f||t>=1.f)continue;
    if(std::hypot(f.position[0]-a.position[0]-t*dx,f.position[2]-a.position[2]-t*dz)<.48f)return true;
   }return false;
  };
  const auto tactics=[&](VitaNpcAgent&a,const auto&target,float nearest,unsigned i,bool ally,bool lane_blocked){
   const float dx=target[0]-a.position[0],dz=target[2]-a.position[2],len=std::max(.1f,std::hypot(dx,dz));
   const bool reload=now<a.reload_until,pressure=now<a.suppressed_until;
   if(reload||pressure){
    a.action=reload?VitaNpcAction::Reload:VitaNpcAction::Retreat;
    // One cover candidate for the active agent, refreshed periodically or after a new hit.
    if(now>=a.next_cover){
     a.next_cover=now+2000000;a.cover_valid=false;
     const float side=(i&1)?1.f:-1.f;
     auto c=a.position;c[0]+=(-dx+side*dz)/len*2.f;c[2]+=(-dz-side*dx)/len*2.f;
     if(distance(c,a.home)<9.5f&&ground.height_at(c[0],c[2],c[1],.45f,.65f,c[1])&&!sight(c,target,90.f)){
      a.cover=c;a.cover_valid=true;
     }
    }
    if(a.cover_valid)move(a,a.cover[0]-a.position[0],a.cover[2]-a.position[2],1.2f);
    else move(a,-dx+((i&1)?dz:-dz)*.45f,-dz+((i&1)?-dx:dx)*.45f,.85f);
    return false;
   }
   const float effective=a.gun==VitaNpcGun::Shotgun?14.f:a.gun==VitaNpcGun::Rifle?22.f:17.f;
   const unsigned phase=unsigned(now/2400000+i)%4;
   // Roles rotate: one fires while another shifts flank or closes distance.
   if(lane_blocked||(phase==1&&nearest>7.f)){
    a.action=VitaNpcAction::Flank;const float side=(i&1)?-1.f:1.f;
    move(a,side*dz+dx*.2f,-side*dx+dz*.2f,.9f);
   }else if(nearest>effective&&phase!=0){
    a.action=VitaNpcAction::Advance;move(a,dx,dz,1.2f);
   }else a.action=VitaNpcAction::Fire;
   // Aim remains on the opponent when standing still; walking keeps its movement heading.
   if(!a.walking)a.yaw=-std::atan2(dx,dz);
   return !a.walking&&!lane_blocked;
  };
  for(unsigned i=0;i<GuardCount;++i){
   if(i!=turn)continue;auto&a=guards[i];begin(a);if(!a.health)continue;
   auto target=player;float nearest=player_health&&sight(a.position,player,32.f)?distance(a.position,player):1000.f;
   if(group)for(unsigned j=0;j<ScoutCount;++j)if(scouts[j].health&&sight(a.position,scouts[j].position,32.f)){
    const float d=distance(a.position,scouts[j].position);if(d<nearest){nearest=d;target=scouts[j].position;a.target=int(j);}
   }
   if(nearest>=1000.f){search(a,enemy_intel,i,patrol);continue;}
   remember(a,enemy_intel,target);
   const bool shoot=tactics(a,target,nearest,i,false,blocked_by_friend(a,target,guards));
   if(!a.next_shot)a.next_shot=now+650000+(i%4)*95000;
   if(shoot&&now>=a.next_shot){
    a.action=VitaNpcAction::Fire;a.shot_time=now;
    const bool short_burst=a.gun==VitaNpcGun::Rifle&&(++a.burst%3)!=0;
    a.next_shot=now+(short_burst?280000:a.gun==VitaNpcGun::Rifle?1500000:850000)+(i%3)*80000;
    const unsigned damage=(++a.shots+i)%3?(a.gun==VitaNpcGun::Shotgun&&nearest<14.f?10u:5u):0;
    events.push_back({false,i,a.target,damage,nearest});
    if(group)ally_intel={a.position,now+4000000};
    if(damage&&group&&a.target>=0)notify_hit(true,unsigned(a.target),a.position,now);
    if(a.shots%(a.gun==VitaNpcGun::Shotgun?2u:a.gun==VitaNpcGun::Rifle?12u:8u)==0){a.reload_until=now+2700000;a.next_shot=a.reload_until;a.burst=0;}
   }
  }
  if(group)for(unsigned i=0;i<ScoutCount;++i){
   if(turn%2||i!=turn/2)continue;auto&a=scouts[i];begin(a);if(!a.health)continue;
   if(rifles)a.gun=VitaNpcGun::Rifle;
   float nearest=1000.f;for(unsigned j=0;j<GuardCount;++j)if(guards[j].health&&sight(a.position,guards[j].position,30.f)){
    const float d=distance(a.position,guards[j].position);if(d<nearest){nearest=d;a.target=int(j);}
   }
   if(a.target<0){search(a,ally_intel,i,false);continue;}
   const auto target=guards[a.target].position;remember(a,ally_intel,target);
   const bool shoot=tactics(a,target,nearest,i,true,blocked_by_friend(a,target,scouts));
   if(!a.next_shot)a.next_shot=now+900000+i*420000;
   if(shoot&&now>=a.next_shot){
    a.action=VitaNpcAction::Fire;a.shot_time=now;++a.shots;
    a.next_shot=now+(a.gun==VitaNpcGun::Rifle&&a.shots%3?350000:a.gun==VitaNpcGun::Pistol?850000:1400000)+i*130000;
    const unsigned damage=(a.shots+i)%(nearest<14.f?2:3)==0?1:0;
    events.push_back({true,i,a.target,damage,nearest});
    if(damage)notify_hit(false,unsigned(a.target),a.position,now);
    if(a.shots%(a.gun==VitaNpcGun::Rifle?12u:a.gun==VitaNpcGun::Shotgun?2u:8u)==0){a.reload_until=now+3200000;a.next_shot=a.reload_until;}
   }
  }
  return events;
 }
};
using VitaNpcBattle=VitaNpcBattleGroup<6,3>;
