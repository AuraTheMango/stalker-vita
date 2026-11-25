#include "vita_weapon_motion.h"
#include <cassert>
#include <cmath>
#include <limits>
#include <cstdio>
int main(){
 VitaWeaponClipRange draw{12,36,1};
 auto frame=draw.sample(16667);assert(frame.first==12&&frame.next==13&&frame.blend>.49f&&frame.blend<.51f);
 auto last=draw.sample(99999999);assert(last.first==47&&last.next==47&&last.blend==0);
 VitaWeaponClipRange compact_draw{80,36,2};
 auto halfway=compact_draw.sample(33333);assert(halfway.first==80&&halfway.next==81&&halfway.blend>.49f&&halfway.blend<.51f);
 assert(compact_draw.duration_us()==1200000&&compact_draw.sample(1200000).first==97);
 VitaWeaponMotion motion;
 assert(motion.update(1,draw,.03f,true)&&motion.drawing());
 assert(motion.draw_sample().first==12);
 for(unsigned i=0;i<6;++i){motion.update(1,draw,.1f,true);motion.aim(true,.1f,true);}
 assert(motion.drawing()&&motion.aim_fraction()==0);const auto frozen=motion.draw_sample();
 for(unsigned i=0;i<100;++i){assert(!motion.update(2,draw,.1f,false));motion.aim(true,.1f,false);}
 assert(motion.draw_sample().first==frozen.first);
 for(unsigned i=0;i<7;++i)motion.update(1,draw,.1f,true);
 assert(!motion.drawing());
 motion.aim(true,.125f,true);assert(std::abs(motion.aim_fraction()-.4f)<.0001f); // delta is bounded to100ms.
 motion.aim(true,.1f,true);assert(std::abs(motion.aim_fraction()-.8f)<.0001f);
 motion.aim(false,.05f,true);assert(std::abs(motion.aim_fraction()-.6f)<.0001f); // reverse in flight.
 motion.aim(true,.1f,true);assert(motion.aim_fraction()==1.f);
 motion.aim(false,.1f,false);assert(motion.aim_fraction()==1.f); // pause.
 motion.aim(false,.1f,true);motion.aim(false,.1f,true);motion.aim(false,.1f,true);assert(!motion.aim_fraction());
 // Changing primary model with the same weapon slot must restart its original draw.
 assert(motion.update(4|(2<<8),{100,20,1},.1f,true)&&motion.drawing()&&motion.draw_sample().first==100);
 assert(motion.update(2,{44,21,1},.1f,true)&&motion.drawing());
 assert(motion.update(0,draw,.1f,true)&&!motion.drawing()&&!motion.aim_fraction());
 assert(motion.update(1,{},.1f,true)&&!motion.drawing()); // missing optional clip remains usable.
 motion.aim(true,std::numeric_limits<float>::quiet_NaN(),true);assert(std::isfinite(motion.aim_fraction()));
 motion.reset();assert(!motion.drawing()&&!motion.aim_fraction());
 // Hold the presentation while the previous grenade finishes, then use the new model's range.
 for(unsigned i=0;i<30;++i)assert(!motion.update(5|(2<<8),{200,11,2},.1f,false));
 assert(!motion.drawing());
 assert(motion.update(5|(2<<8),{200,11,2},.1f,true)&&motion.draw_sample().first==200);

 // Native holster is a transaction: pause holds it and identity cannot change until commit.
 motion.reset();motion.update(1,{},.1f,true);
 VitaWeaponClips rest{};rest[size_t(VitaWeaponClip::Idle)]={10,56,5};
 rest[size_t(VitaWeaponClip::Aim)]={30,56,56};rest[size_t(VitaWeaponClip::Sprint)]={40,20,2};
 motion.sprint(true,.1f,true);auto pose=motion.rest(rest);assert(pose.blend==.5f&&pose.second.first>=40);
 motion.sprint(true,.1f,true);assert(motion.rest(rest).blend==1);
 assert(motion.begin_holster({60,10,2})&&motion.busy()&&!motion.hiding_pose());
 assert(!motion.begin_holster({100,61,2}));
 for(unsigned i=0;i<5;++i){motion.update(1,{},.1f,true);assert(!motion.holster_done());}
 motion.sprint(false,.1f,true);motion.sprint(false,.1f,true);assert(motion.hiding_pose());
 motion.update(1,{},.1f,true);auto hide=motion.holster_sample();assert(hide.first>=60);
 for(unsigned i=0;i<30;++i)motion.update(1,{},.1f,false);
 assert(motion.holster_sample().first==hide.first&&!motion.holster_done());
 for(unsigned i=0;i<4;++i)motion.update(1,{},.1f,true);assert(motion.holster_done());
 assert(motion.update(2,{100,61,2},.1f,true)&&motion.drawing()&&!motion.holstering());
 // ADS returns smoothly before the hide clip starts.
 motion.reset();motion.update(1,{},.1f,true);
 for(unsigned i=0;i<3;++i)motion.aim(true,.1f,true);
 assert(motion.begin_holster({60,10,2})&&!motion.hiding_pose());
 for(unsigned i=0;i<3;++i){motion.update(1,{},.1f,true);motion.aim(false,.1f,true);}
 assert(motion.hiding_pose()&&!motion.holster_done());
 for(const auto&r:rest)for(uint64_t t=0;t<10000000;t+=16667){
  const auto f=r.loop_sample(t);const auto count=r.source_frames?(r.source_frames+r.step-1)/r.step:1;
  assert(f.blend>=0&&f.blend<=1);
  if(r.source_frames)assert(f.first>=r.first&&f.next>=r.first&&f.first<r.first+count&&f.next<r.first+count);
 }
 const auto loop=rest[0].loop_sample(rest[0].duration_us()-1);assert(loop.next==rest[0].first);
 assert(rest[0].loop_sample(rest[0].duration_us()).first==rest[0].first);

 puts("Weapon draw/aim: original clip timing, fractional poses, pause, reversal, model/slot changes, holster, missing clips and reset passed");
}
