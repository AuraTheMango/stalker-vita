#include "vita_cinematic_state.h"
#include "vita_trader_model.h"
#include <cassert>
#include <iostream>
int main(){
 for(unsigned d=0;d<2;++d)for(unsigned l=0;l<2;++l)for(unsigned t=0;t<2;++t)
  assert(vita_should_play_intro(d,l,t)==(d&&!l&&!t));
 assert(vita_cinematics.size()==13);
 VitaCinematicButtons keys;
 assert(!keys.update(3,3));assert(!keys.update(3,3));assert(!keys.update(0,3));
 assert(keys.update(1,3)==1);assert(!keys.update(1,3));assert(!keys.update(0,3));assert(keys.update(2,3)==2);
 VitaMovieClock clock;clock.begin(10);assert(!clock.finished(false)&&!clock.timed_out(10000000));
 assert(clock.timed_out(12000011));clock.frame(13000000,0);assert(clock.finished(false));
 clock.pause(true,14000000);assert(!clock.finished(false)&&!clock.timed_out(99999999));
 clock.pause(false,100000000);assert(!clock.timed_out(101000000));assert(clock.timed_out(108000001));
 VitaTraderScene scene;scene.start(100,1666666);assert(scene.phase(100)==VitaTraderScenePhase::Wait);
 assert(scene.phase(5000100)==VitaTraderScenePhase::Transition);
 assert(scene.phase(6666766)==VitaTraderScenePhase::Speech);
 assert(scene.begin_voice(6666766)&&!scene.begin_voice(6666767));
 assert(!scene.update(35000000,false));assert(scene.update(36246766,false)&&!scene.active);
 scene.start(1,1666666);assert(scene.update(1000,true)&&!scene.active&&!scene.begin_voice(7000000));
 VitaTraderClipRange clip{7,25,50};
 for(uint64_t t=0;t<4000000;t+=1000){
  const auto s=clip.sample(t,clip.duration_us(),false);assert(s.first>=7&&s.first<32&&s.next>=7&&s.next<32&&s.blend>=0&&s.blend<1);
 }
 const auto end=clip.sample(9000000,clip.duration_us());assert(end.first==31&&end.next==31);
 std::cout<<"Cinematics: new-game/load/transition gating, 13 entries, release debounce, pause/timeouts/EOF, trader phases/voice/skip and frame bounds passed\n";
}
