#pragma once
#include "vita_trader_model.h"
#include <cmath>
// Transient first-person presentation. No ammo, inventory or save state lives here.
class VitaWeaponMotion {
 unsigned m_identity=0;VitaWeaponClipRange m_draw{};double m_elapsed=0;float m_aim=0,m_sprint=0;double m_rest=0;VitaWeaponClipRange m_hide{};double m_hide_time=0;bool m_hiding=false;
 static float delta(float dt){return std::isfinite(dt)?std::clamp(dt,0.f,.1f):0.f;}
public:
 bool update(unsigned identity,const VitaWeaponClipRange&draw,float dt,bool interactive){
  if(!interactive)return false;
  if(identity!=m_identity){m_identity=identity;m_draw=identity?draw:VitaWeaponClipRange{};m_elapsed=m_rest=0;m_aim=m_sprint=0;m_hiding=false;return true;}
  
  if(m_hiding&&hiding_pose())m_hide_time=std::min(double(m_hide.duration_us()),m_hide_time+delta(dt)*1000000.);
  else if(!m_hiding)m_elapsed=std::min(double(m_draw.duration_us()),m_elapsed+delta(dt)*1000000.);
  m_rest+=delta(dt)*1000000.;return false;
 }
 void aim(bool target,float dt,bool interactive){
  if(!interactive)return;
  // Original CWeapon::UpdateHudAdditonal / ROTATION_TIME = 0.25 seconds.
  const float change=delta(dt)/.25f;
  m_aim=std::clamp(m_aim+((target&&!busy())?change:-change),0.f,1.f);
 }
 bool drawing()const{return !m_hiding&&m_identity&&m_draw.source_frames&&m_elapsed<m_draw.duration_us();}
 float aim_fraction()const{return m_aim;}
 VitaWeaponFrameSample draw_sample()const{return m_draw.sample(uint64_t(m_elapsed));}

 bool begin_holster(const VitaWeaponClipRange&clip){
  if(m_hiding||drawing())return false;
  m_hide=clip;m_hide_time=0;m_hiding=true;return true;
 }
 bool holstering()const{return m_hiding;}
 bool hiding_pose()const{return m_hiding&&m_aim<=0.f&&m_sprint<=0.f;}
 bool holster_done()const{return hiding_pose()&&m_hide_time>=m_hide.duration_us();}
 bool busy()const{return drawing()||holstering();}
 VitaWeaponFrameSample holster_sample()const{return m_hide.sample(uint64_t(m_hide_time));}
 void sprint(bool target,float dt,bool interactive){
  if(!interactive)return;
  const float change=delta(dt)/.2f;
  m_sprint=std::clamp(m_sprint+((target&&!busy()&&!m_aim)?change:-change),0.f,1.f);
 }
 VitaWeaponPoseBlend rest(const VitaWeaponClips&clips)const{
  const auto idle=clips[size_t(VitaWeaponClip::Idle)].loop_sample(uint64_t(m_rest));
  if(m_aim)return {idle,clips[size_t(VitaWeaponClip::Aim)].sample(0),m_aim};
  const auto&run=clips[size_t(VitaWeaponClip::Sprint)];
  return run.source_frames?VitaWeaponPoseBlend{idle,run.loop_sample(uint64_t(m_rest)),m_sprint}:VitaWeaponPoseBlend{idle};
 }
 void reset(){*this=VitaWeaponMotion{};}
};
