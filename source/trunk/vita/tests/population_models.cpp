#include "vita_trader_model.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cmath>
#include <cstdio>
std::vector<uint8_t> get(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==3);const std::string root=argv[1],clips=std::string(argv[2])+"/";
 const auto params=get(clips+"params"),idle=get(clips+"idle"),walk=get(clips+"walk");
 const char*paths[]={"neytral/stalker_neytral_balon_5.ogf","dolg/stalker_do_balon_4.ogf","dolg/stalker_do_balon_4.ogf","bandit/stalker_bandit_3.ogf"};
 size_t bytes=0;
 for(unsigned k=0;k<4;++k){
  const auto model=get(root+"/"+paths[k]);VitaStalkerMesh parts[2];VitaStalkerWeaponPose pose;VitaNpcRanges ranges;
  float head[3]={};bool posed=false;
  assert(read_vita_stalker_model(model.data(),model.size(),params,idle,parts,head,posed,&walk,&pose)&&posed&&pose.ready);
  VitaNpcMotions motion;
  const unsigned rifle[]={262,263,1340,1342,1349,78},shotgun[]={269,270,1350,1352,1359,78};
  const unsigned*ids=k==2?shotgun:rifle;
  for(unsigned i=0;i<6;++i)motion[i]=get(clips+"clip-"+std::to_string(ids[i]));
  assert(read_vita_npc_animations(model.data(),model.size(),params,idle,walk,motion,parts,pose,ranges));
  size_t b=0;for(const auto&p:parts){for(float x:p.walk_positions)assert(std::isfinite(x));b+=p.walk_positions.size()*4;}
  bytes+=b;printf("bank=%u %s frames=%zu positions_bytes=%zu head=%.2f\n",k,paths[k],pose.walk.size(),b,head[1]);
 }
 printf("Four shared population animation banks position_bytes=%zu\n",bytes);
 assert(bytes<24*1024*1024);
}
