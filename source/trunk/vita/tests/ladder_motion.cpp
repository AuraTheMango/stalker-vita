
#include "vita_ladder_motion.h"
#include "vita_cform_ground.h"
#include "vita_save.cpp"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <limits>
int main(int argc,char**argv){
 assert(argc==3);std::filesystem::create_directories(argv[2]);
 const auto file=std::filesystem::path(argv[1])/"levels/l03u_agr_underground/level.cform";
 FILE*f=fopen(file.c_str(),"rb");assert(f);VitaCformGround ground;
 const auto read=[](void*p,void*out,size_t n){return fread(out,1,n,(FILE*)p)==n;};
 assert(ground.load(read,f,std::filesystem::file_size(file),-82,-71,{},nullptr,true));fclose(f);
 unsigned samples=0;
 for(size_t i=1;i<VitaLadderMotion::route.size();++i){
  const auto a=VitaLadderMotion::route[i-1],b=VitaLadderMotion::route[i];
  assert(VitaLadderMotion::clear(ground,a,b));
  for(unsigned j=0;j<=200;++j){auto p=a;for(unsigned k=0;k<3;++k)p[k]+=(b[k]-a[k])*j/200.f;
   assert(VitaLadderMotion::clear(ground,p,p));++samples;
  }
 }
 for(bool down:{false,true})for(float fps:{18.f,30.f,60.f}){
  VitaLadderMotion motion;const auto entry=down?motion.route.back():motion.route.front(),exit=down?motion.route.front():motion.route.back();
  assert(motion.begin(ground,down,entry,1.7f,-3.1f,1.5f));
  assert(!motion.begin(ground,down,entry,1.7f,0,1.5f));
  assert(motion.pose().feet==entry&&motion.checkpoint()==entry);
  // No progress until weapon holster finishes; pause holds the attach camera too.
  for(unsigned i=0;i<60;++i)motion.update(1/fps,down?-1:1,false,false,true);
  const auto paused=motion.pose();
  for(unsigned i=0;i<60;++i)motion.update(1/fps,down?-1:1,false,true,false,1,1);
  assert(motion.pose().feet==paused.feet&&motion.pose().yaw==paused.yaw);
  motion.update(1/fps,0,false,true,true);
  // Descending automatically approaches the rungs through the pipe bend.
  for(unsigned i=0;i<unsigned(fps*20)&&motion.automatic();++i)motion.update(1/fps,0,false,true,true);
  const auto at=motion.progress();motion.update(.1f,0,false,true,true);assert(motion.progress()==at);
  for(unsigned i=0;i<unsigned(fps*2);++i)motion.update(1/fps,down?-1:1,false,true,true);
  const auto midway=motion.progress();
  // Reverse direction while attached, then resume.
  for(unsigned i=0;i<unsigned(fps*.3f);++i)motion.update(1/fps,down?1:-1,false,true,true);
  assert(down?motion.progress()>midway:motion.progress()<midway);
  
  VitaInventory inventory;assert(inventory.grant_starting_equipment()&&inventory.receive_flash()&&inventory.deliver_flash());
  VitaSaveState save;save.inventory=inventory.state();save.zone=3;save.story=6;save.ground=motion.checkpoint()[1];
  save.eye=motion.checkpoint();save.eye[1]+=1.7f;save.yaw=motion.checkpoint_yaw();save.pitch=motion.checkpoint_pitch();
  assert(write_vita_slot(argv[2],1,save));VitaSaveState restored;assert(read_vita_slot(argv[2],1,restored));
  float floor=restored.ground;assert(ground.support_at(restored.eye[0],restored.eye[2],floor,.25f,.25f,floor));
  assert(restored.zone==3&&std::abs(floor-restored.ground)<.1f);
  bool finished=false;unsigned ticks=0;
  for(;ticks<unsigned(fps*40)&&!finished;++ticks)finished=motion.update(1/fps,down?-1:1,false,true,true);
  assert(finished&&!motion.active()&&VitaLadderMotion::distance(motion.pose().feet,exit)<.001f);
  printf("Ladder %s %.0ffps completed in %u ticks; safe checkpoint save/read passed\n",down?"down":"up",fps,ticks);
 }

 // Complete the upper/lower pipe exit with the stick released, then regain real walking.
 for(bool down:{false,true}){
  VitaLadderMotion motion;assert(motion.begin(ground,down,down?motion.route.back():motion.route.front(),1.7f,0,1.57f));
  bool crossed=false,finished=false;
  for(unsigned i=0;i<1800&&!crossed;++i){
   finished=motion.update(1/30.f,down?-1:1,false,true,true);
   crossed=down?motion.progress()<motion.lower_rungs()-.02f:motion.progress()>motion.upper_exit_commit()+.02f;
  }
  assert(crossed&&!finished);
  const auto pause=motion.pose();
  for(unsigned i=0;i<90;++i)motion.update(1/30.f,0,false,true,false);
  assert(motion.pose().feet==pause.feet);
  for(unsigned i=0;i<1200&&!finished;++i)finished=motion.update(1/30.f,0,false,true,true);
  assert(finished&&!motion.active());
  if(!down){
   const auto landing=motion.pose().feet;unsigned ways=0;
   for(auto d:std::array<std::array<float,2>,4>{{{.5f,0},{-.5f,0},{0,.5f},{0,-.5f}}}){
    float x=landing[0]+d[0],z=landing[2]+d[1],y=landing[1];bool contact=false;
    assert(ground.walk_move(landing[0],landing[2],landing[1],x,y,z,contact,nullptr,.45f,1.8f));
    if(((x-landing[0])*d[0]+(z-landing[2])*d[1])/.5f>.35f)++ways;
   }
   assert(ways==4);
   printf("Upper exit: automatic finish with released stick; four standing walk directions free\n");
   motion.suppress_prompt(1000000);
   assert(!motion.offers(true,landing,-1.57f,1200000)); // cooldown even facing back.
   assert(!motion.offers(true,landing,1.57f,2000000)); // facing the room.
   assert(motion.offers(true,landing,-1.57f,2000000)); // deliberately facing the ladder.
  }
 }
 // Saves from the previous build can still attach from the old upper landing.
 VitaLadderMotion legacy;assert(legacy.begin(ground,true,{-78.f,-6.8732f,-70.86f},1.7f,-1.57f,1.57f));
 // Circle returns along the same physical path, without teleporting.
 VitaLadderMotion motion;assert(motion.begin(ground,false,motion.route.front(),1.7f,0,1.57f));
 for(unsigned i=0;i<120;++i)motion.update(1/30.f,1,false,true,true);
 auto before=motion.pose().feet;motion.update(1/30.f,0,true,true,true);
 assert(VitaLadderMotion::distance(before,motion.pose().feet)<.06f);
 for(unsigned i=0;i<600&&motion.active();++i)motion.update(1/30.f,0,false,true,true);
 assert(!motion.active()&&VitaLadderMotion::distance(motion.pose().feet,motion.route.front())<.001f);
 auto invalid=motion.route.front();invalid[0]+=4;
 assert(!motion.begin(ground,false,invalid,1.7f,0,1.57f));
 printf("%u original CFORM body samples, both directions, 18/30/60fps, pause, reversal, return and safe saves passed\n",samples);
}
