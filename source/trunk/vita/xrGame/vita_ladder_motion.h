#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// clmbl#5, Agroprom underground. The bends follow the original pipe, not a
// diagonal between the two quest markers. Body clearance is 1.20m in the pipe.
class VitaLadderMotion {
public:
 using Point=std::array<float,3>;
 inline static constexpr std::array<Point,10> route={{
  {-87.f,-15.870f,-71.5f},{-85.8f,-14.67f,-71.f},{-83.4f,-14.37f,-71.f},
  {-83.15f,-14.f,-70.86f},{-83.15f,-6.8732f,-70.86f},
  {-82.10f,-5.0732f,-70.85f},{-80.75f,-4.9232f,-70.85f},
  {-78.65f,-5.0732f,-70.85f},{-78.20f,-5.8232f,-70.85f},{-78.f,-6.8732f,-70.86f}
 }};
 struct Pose{Point feet{};float eye_height=1.1f,yaw=0,pitch=1.57f;};
 static float distance(Point a,Point b){float n=0;for(unsigned i=0;i<3;++i)n+=(a[i]-b[i])*(a[i]-b[i]);return std::sqrt(n);}
 static float length(){float n=0;for(size_t i=1;i<route.size();++i)n+=distance(route[i-1],route[i]);return n;}
 // Capsule traces at five radial points. Extend segment ends past the ray's
 // 35mm origin tolerance so a thin wall cannot disappear between short steps.
 template<class Ground>static bool clear(const Ground&ground,Point a,Point b,float height=1.2f){
  for(auto offset:std::array<std::array<float,2>,5>{{{0,0},{.18f,0},{-.18f,0},{0,.18f},{0,-.18f}}}){
   const float up[]={0,1,0},base[]={b[0]+offset[0],b[1]+.08f,b[2]+offset[1]};
   
   if(ground.blocks_ray(base,up,height-.08f))return false;
   const unsigned samples=unsigned(std::ceil(distance(a,b)/.08f));
   for(unsigned j=0;j<=samples;++j){
    const float t=samples?float(j)/samples:0;
    const float point[]={a[0]+(b[0]-a[0])*t+offset[0],a[1]+(b[1]-a[1])*t+.05f,a[2]+(b[2]-a[2])*t+offset[1]};
    if(ground.blocks_ray(point,up,height-.05f))return false;
   }
   for(float h:{.08f,height*.25f,height*.5f,height*.75f,height-.05f}){
    float start[]={a[0]+offset[0],a[1]+h,a[2]+offset[1]};
    float dir[]={b[0]-a[0],b[1]-a[1],b[2]-a[2]};const float n=distance(a,b);
    if(n<.0001f)continue;
    for(unsigned i=0;i<3;++i){dir[i]/=n;start[i]-=dir[i]*.05f;}
    if(ground.blocks_ray(start,dir,n+.1f))return false;
   }
  }return true;
 }
 
 template<class Ground>static bool route_clear(const Ground&ground){
  for(size_t i=1;i<route.size();++i)if(!clear(ground,route[i-1],route[i]))return false;
  return true;
 }
 template<class Ground>bool begin(const Ground&ground,bool from_top,Point feet,float eye_height,float yaw,float pitch,bool route_verified=false){
  if(active())return false;
  const auto entry=from_top?route.back():route.front();
  if(distance(feet,entry)>1.5f||!clear(ground,feet,entry,eye_height+.1f))return false;
  for(const auto&end:{route.front(),route.back()}){
   float floor=end[1];const float pos[]={end[0],end[1]+.05f,end[2]},up[]={0,1,0};
   if(!ground.height_at(end[0],end[2],floor,.25f,.25f,floor)||
      std::abs(floor-end[1])>.1f||ground.blocks_ray(pos,up,1.8f))return false;
  }
  // Check once when attaching; no collision search or allocation each frame.
  if(!route_verified&&!route_clear(ground))return false;
  m_stage=1;m_from_top=from_top;m_origin=feet;m_eye=eye_height;m_yaw=yaw;m_pitch=pitch;
  m_progress=from_top?length():0;m_clock=m_sway=m_look_x=m_look_y=0;m_return=false;
  return true;
 }
 // axis: up = positive world ascent, down = descent. No input means stop.
 bool update(float seconds,float axis,bool return_to_entry,bool hidden,bool interactive,float look_x=0,float look_y=0){
  if(!active()||!interactive)return false;
  const float dt=std::isfinite(seconds)?std::clamp(seconds,0.f,.1f):0;
  if(return_to_entry)m_return=true;
  if(!std::isfinite(look_x))look_x=0;if(!std::isfinite(look_y))look_y=0;
  m_look_x=std::clamp(m_look_x+look_x*dt,-.4f,.4f);
  m_look_y=std::clamp(m_look_y+look_y*dt,-.25f,.25f);
  if(m_stage==1){m_clock=std::min(.35f,m_clock+dt);if(hidden&&m_clock>=.35f){m_stage=2;m_clock=0;}return false;}
  if(m_stage==3){m_clock+=dt;if(m_clock>=.25f){m_stage=0;return true;}return false;}
  axis=m_return?(m_from_top?1.f:-1.f):std::isfinite(axis)?std::clamp(axis,-1.f,1.f):0;
  if(std::abs(axis)<.15f)return false;
  const float step=axis*1.4f*dt,previous=m_progress;
  m_progress=std::clamp(m_progress+step,0.f,length());m_sway+=std::abs(m_progress-previous);
  if((axis>0&&m_progress>=length())||(axis<0&&m_progress<=0)){m_stage=3;m_clock=0;}
  return false;
 }
 Pose pose()const{
  Point feet=route.front();float at=m_progress;
  for(size_t i=1;i<route.size();++i){const float n=distance(route[i-1],route[i]);
   if(at<=n||i==route.size()-1){const float t=std::clamp(at/n,0.f,1.f);for(unsigned k=0;k<3;++k)feet[k]=route[i-1][k]+(route[i][k]-route[i-1][k])*t;break;}at-=n;
  }
  const auto smooth=[](float t){return t*t*(3.f-2.f*t);};
  float eye=1.1f;
  if(m_stage==1){const float t=smooth(std::min(1.f,m_clock/.35f));
   for(unsigned k=0;k<3;++k)feet[k]=m_origin[k]+(feet[k]-m_origin[k])*t;eye=m_eye+(eye-m_eye)*t;
  }else if(m_stage==3)eye+= (m_eye-eye)*smooth(std::min(1.f,m_clock/.25f));
  // Body/step rhythm follows distance, so stopping or pausing freezes it.
  const float bob=m_stage==2?std::sin(m_sway*12.f)*.01f:0;
  float yaw=1.5707963f+m_look_x,pitch=1.82f+m_look_y;
  if(m_stage==1){const float t=smooth(std::min(1.f,m_clock/.35f));
   yaw=m_yaw+std::remainder(yaw-m_yaw,6.2831853f)*t;pitch=m_pitch+(pitch-m_pitch)*t;
  }
  return {feet,eye+bob,yaw,pitch};
 }
 bool active()const{return m_stage!=0;}
 bool waiting_for_weapon()const{return m_stage==1;}
 Point checkpoint()const{return m_from_top?route.back():route.front();}
 float checkpoint_yaw()const{return m_yaw;}
 float checkpoint_pitch()const{return m_pitch;}
 float progress()const{return m_progress;}
 void reset(){*this=VitaLadderMotion{};}
private:
 unsigned m_stage=0;bool m_from_top=false,m_return=false;Point m_origin{};
 float m_progress=0,m_clock=0,m_eye=1.7f,m_yaw=0,m_pitch=1.57f,m_sway=0,m_look_x=0,m_look_y=0;
};
