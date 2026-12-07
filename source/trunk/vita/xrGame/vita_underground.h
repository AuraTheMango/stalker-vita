#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

// Positions of kat_m_bloodsucker_e and kat2_m_controller_old_0000 in original all.spawn.
inline constexpr std::array<std::array<float,3>,2> vita_mutant_spawns={{
 {-111.36169f,-16.47663f,-50.85683f},{-68.60979f,-3.92579f,-140.45349f}
}};
struct VitaMutantState{
 bool initialized=false;
 std::array<unsigned,2>health{12,18};
 std::array<std::array<float,3>,2>position=vita_mutant_spawns;
 bool valid()const{
  if(health[0]>12||health[1]>18)return false;
  for(const auto&p:position)for(float n:p)if(!std::isfinite(n)||std::abs(n)>2000)return false;
  return true;
 }
};
enum class VitaMutantAction:unsigned{Idle,Walk,Attack,Psy,Hit,Dead};
struct VitaMutantEvent{unsigned actor=0,kind=0,damage=0;}; // attack, hit, death, warning
class VitaUnderground {
public:
 VitaMutantState saved;
 struct Motion{VitaMutantAction action=VitaMutantAction::Idle;float yaw=0;uint64_t since=0,next_attack=0,contact=0,next_sound=0;std::array<float,3>known{};bool pending=false;};
 std::array<Motion,2>motion{};
 bool ready=false;
 uint64_t last=0;
 template<class Ground>bool restore(const VitaMutantState&s,Ground&g){
  if(!s.valid())return false;saved=s;
  if(!saved.initialized){
   for(unsigned i=0;i<2;++i){auto&p=saved.position[i];float y=p[1];
    if(!g.height_at(p[0],p[2],y,.8f,1.f,y))return false;p[1]=y;}
   saved.initialized=true;
  }
  motion={};last=0;ready=true;return true;
 }
 void pause(uint64_t d){
  if(last)last+=d;
  for(auto&m:motion)for(auto*t:{&m.since,&m.next_attack,&m.contact,&m.next_sound})if(*t)*t+=d;
 }
 bool damage(unsigned i,unsigned n,uint64_t now){
  if(!ready||i>=2||!saved.health[i]||!n)return false;
  saved.health[i]-=std::min(saved.health[i],n);
  auto&m=motion[i];m.action=saved.health[i]?VitaMutantAction::Hit:VitaMutantAction::Dead;m.since=now;m.pending=false;
  m.next_attack=now+1200000;return !saved.health[i];
 }
 template<class Ground>std::array<VitaMutantEvent,2> update(Ground&g,uint64_t now,const std::array<float,3>&player,bool enabled){
  std::array<VitaMutantEvent,2>events{};
  if(!ready||!enabled){if(last&&now>last)pause(now-last);last=now;return events;}
  if(last&&now-last<100000)return events;float dt=last?std::min(.15f,float(now-last)/1e6f):.1f;last=now;
  for(unsigned i=0;i<2;++i){
   auto&m=motion[i];auto&p=saved.position[i];events[i].actor=i;
   if(!saved.health[i]){m.action=VitaMutantAction::Dead;continue;}
   const float dx=player[0]-p[0],dy=player[1]-p[1],dz=player[2]-p[2],distance=std::hypot(dx,dz);
   const float origin[]={p[0],p[1]+1.25f,p[2]},vx=dx,vy=dy+.8f-1.25f,vz=dz;
   const float length=std::sqrt(vx*vx+vy*vy+vz*vz),ray[]={vx/std::max(.01f,length),vy/std::max(.01f,length),vz/std::max(.01f,length)};
   const bool visible=std::abs(dy)<4.f&&distance<(i?28.f:24.f)&&!g.blocks_ray(origin,ray,std::max(0.f,length-.2f));
   if(visible){m.known=player;m.contact=now+4000000;m.yaw=-std::atan2(dx,dz);}
   if(m.action==VitaMutantAction::Hit&&now-m.since<450000)continue;
   if(m.pending){
    if(now-m.since<(i?1400000u:500000u))continue;
    m.pending=false;const bool reaches=visible&&distance<(i?28.f:2.6f);
    if(reaches)events[i]={i,1,i?15u:18u};
    m.next_attack=now+(i?4500000:1800000);m.action=VitaMutantAction::Idle;m.since=now;continue;
   }
   if(visible&&distance<(i?28.f:2.6f)&&now>=m.next_attack){
    m.action=i?VitaMutantAction::Psy:VitaMutantAction::Attack;m.since=now;m.pending=true;
    events[i]={i,4,0};continue;
   }
   m.action=VitaMutantAction::Idle;
   if(m.contact>now&&distance>(i?12.f:2.f)){
    float mx=m.known[0]-p[0],mz=m.known[2]-p[2],n=std::max(.01f,std::hypot(mx,mz));
    const float speed=i?.8f:2.7f;float x=p[0]+mx/n*speed*dt,z=p[2]+mz/n*speed*dt,y=p[1];
    g.slide_move(p[0],p[2],y,x,z);
    if(g.height_at(x,z,y,.35f,.45f,y)&&std::hypot(x-p[0],z-p[2])>.005f){
     m.yaw=-std::atan2(x-p[0],z-p[2]);p={x,y,z};m.action=VitaMutantAction::Walk;
    }
   }
  }return events;
 }
};
