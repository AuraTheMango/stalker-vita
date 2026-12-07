#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <limits>

// Stable IDs, bounded records and play-time dates; legacy discoveries have no invented date.
struct VitaPdaEvent { unsigned id=0,seconds=0; };
struct VitaPdaHistory {
 uint64_t articles=0;
 unsigned hostile_kills=0,friendly_kills=0,mutant_kills=0,shots=0,hits=0;
 std::array<VitaPdaEvent,48>events{};
 unsigned count=0;
 void record(unsigned id,unsigned seconds) {
  if(!id)return;
  for(unsigned i=0;i<count;++i)if(events[i].id==id)return;
  if(count==events.size()){std::move(events.begin()+1,events.end(),events.begin());--count;}
  events[count++]={id,seconds};
 }
 void discover(unsigned item){if(item<64)articles|=uint64_t(1)<<item;}
 bool knows(unsigned item)const{return item<64&&(articles&(uint64_t(1)<<item));}
 static void increment(unsigned&n,unsigned by=1){n=std::min(10000000u,n+std::min(by,10000000u-n));}
 unsigned rank_points=0;
 static unsigned kill_points(unsigned rank){return rank<300?1:rank<600?2:rank<900?3:4;}
 void killed(bool friendly,bool mutant,unsigned points){
  increment(mutant?mutant_kills:friendly?friendly_kills:hostile_kills);
  increment(rank_points,points);
 }
 unsigned score()const{return rank_points;}

 bool valid()const{
  if(rank_points>10000000||count>events.size()||hostile_kills>10000000||friendly_kills>10000000||mutant_kills>10000000||shots>10000000||hits>10000000)return false;
  for(unsigned i=0;i<events.size();++i){
   if(i<count){if(!events[i].id||events[i].id>128||events[i].seconds>10000000)return false;
    for(unsigned j=0;j<i;++j)if(events[i].id==events[j].id)return false;
   }else if(events[i].id||events[i].seconds)return false;
  }return true;
 }
};
