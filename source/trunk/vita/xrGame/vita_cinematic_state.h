#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
enum class VitaMovieResult { Finished,Skipped,Missing,Failed };
struct VitaCinematicEntry {const char*file;const char*french;const char*english;};
inline constexpr std::array<VitaCinematicEntry,13> vita_cinematics={{
 {"intro_stalker","Introduction","Introduction"},{"dream_rats","R\xea" "ve : X18","Dream: X18"},
 {"dream_doctor","R\xea" "ve : Yantar","Dream: Yantar"},{"dream_sarcofag","R\xea" "ve : Radar","Dream: Radar"},
 {"final_blind","Fin 1","Ending 1"},{"final_gold","Fin 2","Ending 2"},{"final_apocal","Fin 3","Ending 3"},
 {"final_to_monolith","Fin 4","Ending 4"},{"final_immortal","Fin 5","Ending 5"},
 {"dream_doctor_2","Fin 6","Ending 6"},{"final_peace","Fin 7","Ending 7"},
 {"intro_gsc","Logo GSC","GSC logo"},{"intro_thq","Logo THQ","THQ logo"}
}};
struct VitaMovieClock {
 uint64_t started=0,last_progress=0,last_stamp=0;bool got_frame=false,paused=false;
 void begin(uint64_t now){started=last_progress=now;last_stamp=0;got_frame=paused=false;}
 void frame(uint64_t now,uint64_t stamp){got_frame=true;last_progress=now;last_stamp=stamp;}
 void pause(bool value,uint64_t now){paused=value;last_progress=now;}
 bool timed_out(uint64_t now)const{return !paused&&now-last_progress>(got_frame?8000000u:12000000u);}
 bool finished(bool active)const{return got_frame&&!paused&&!active;}
};
inline bool vita_should_play_intro(bool has_data,bool load,bool transition){return has_data&&!load&&!transition;}
// Do not inherit a held confirmation/skip button from a menu or the previous scene.
struct VitaCinematicButtons {
 bool armed=false;unsigned previous=0;
 unsigned update(unsigned buttons,unsigned relevant){
  if(!armed){previous=buttons;if(!(buttons&relevant))armed=true;return 0;}
  const unsigned pressed=buttons&~previous;previous=buttons;return pressed;
 }
};

enum class VitaTraderScenePhase { Wait,Transition,Speech,Finished };
struct VitaTraderScene {
 uint64_t started=0,transition_us=0,speech_us=29580000;bool active=false,voice_started=false;
 void start(uint64_t now,uint64_t transition,uint64_t speech=29580000){started=now;transition_us=transition;speech_us=speech;active=true;voice_started=false;}
 VitaTraderScenePhase phase(uint64_t now)const{
  const auto age=now-started;if(age<5000000)return VitaTraderScenePhase::Wait;
  if(age<5000000+transition_us)return VitaTraderScenePhase::Transition;
  if(age<5000000+transition_us+speech_us)return VitaTraderScenePhase::Speech;
  return VitaTraderScenePhase::Finished;
 }
 uint64_t clip_time(uint64_t now)const{
  const auto p=phase(now);const auto age=now-started;
  return p==VitaTraderScenePhase::Wait?age:p==VitaTraderScenePhase::Transition?age-5000000:
   p==VitaTraderScenePhase::Speech?age-5000000-transition_us:0;
 }
 bool update(uint64_t now,bool skip){
  if(!active)return false;if(skip||phase(now)==VitaTraderScenePhase::Finished){active=false;return true;}return false;
 }
 bool begin_voice(uint64_t now){
  if(active&&!voice_started&&phase(now)==VitaTraderScenePhase::Speech){voice_started=true;return true;}return false;
 }
};
