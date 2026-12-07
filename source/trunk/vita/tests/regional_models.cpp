#include "vita_trader_model.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
std::vector<uint8_t> bytes(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==3);std::string base=std::string(argv[1])+"/",clips=std::string(argv[2])+"/";
 auto params=bytes(clips+"params"),idle=bytes(clips+"77"),walk=bytes(clips+"127"),unarmed=bytes(clips+"1414");
 for(const char*name:{"soldier/soldier_bandana_6","novice/green_stalker_2","dolg/stalker_do_balon_4"}){
  auto ogf=bytes(base+"meshes/actors/"+name+".ogf");bool civilian=std::string(name)=="novice/green_stalker_2";
  VitaStalkerMesh parts[2];VitaStalkerWeaponPose pose;float head[3]={};bool posed=false;
  assert(read_vita_stalker_model(ogf.data(),ogf.size(),params,civilian?unarmed:idle,parts,head,posed,&walk,&pose));
  assert(posed&&pose.ready&&head[1]>.5f&&head[1]<2.f);
  if(civilian){
   VitaNpcMotions motions;unsigned ids[]={654,656,1414,1414,1414,78};
   for(unsigned i=0;i<6;++i)motions[i]=bytes(clips+std::to_string(ids[i]));
   VitaNpcRanges ranges;assert(read_vita_npc_animations(ogf.data(),ogf.size(),params,unarmed,walk,motions,parts,pose,ranges));
   assert(ranges[0].count>1&&ranges[1].count>1);
   size_t vertices=0;for(auto&p:parts){vertices+=p.vertices.size();for(float v:p.walk_positions)assert(std::isfinite(v));}
   assert(vertices>100&&vertices<30000);
   printf("Civilian native unarmed clips: %zu vertices, idle frames %u/%u, shared bank valid\n",vertices,unsigned(ranges[0].count),unsigned(ranges[1].count));
  }else printf("%s: native model posed and finite\n",name);
 }
}
