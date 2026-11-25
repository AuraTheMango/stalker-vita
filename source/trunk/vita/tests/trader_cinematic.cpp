#include "vita_trader_model.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <cstring>
std::vector<uint8_t>get(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==2);auto model=get(std::string(argv[1])+"/meshes/actors/trader/trader.ogf");
 auto motion=get(std::string(argv[1])+"/meshes/actors/trader_animation.omf");
 std::vector<VitaTraderVertex>vertices;std::vector<uint16_t>indices;std::string texture;float target[3]{};
 std::vector<float>positions;VitaTraderIntroSequence seq;
 assert(read_vita_trader_model(model.data(),model.size(),motion.data(),motion.size(),vertices,indices,texture,target,positions,&seq));
 assert(seq.ready);size_t frames=0;
 for(unsigned i=0;i<4;++i){const auto&r=seq.clips[i];assert(r.first==frames&&r.count>0&&r.source_frames>0);
  frames+=r.count;std::cout<<"clip="<<i<<" frames="<<r.count<<" source_frames="<<r.source_frames<<" duration_us="<<r.duration_us()<<"\n";}
 assert(positions.size()==frames*vertices.size()*3&&positions.size()*4<=24*1024*1024);
 for(float x:positions)assert(std::isfinite(x)&&std::abs(x)<20);
 assert(seq.clips[2].source_frames==701);
 std::cout<<"position_bytes="<<positions.size()*4<<" vertices="<<vertices.size()<<"\n";
 // Corrupt an optional clip after its header: planning succeeds, baking fails.
 auto damaged=motion;const char clip_name[]="spinka_idle";
 auto name=std::search(damaged.begin(),damaged.end(),clip_name,clip_name+sizeof(clip_name));assert(name!=damaged.end());
 const size_t frame_offset=size_t(name-damaged.begin())+sizeof(clip_name);
 const uint32_t inconsistent_frames=1;
 std::memcpy(damaged.data()+frame_offset,&inconsistent_frames,sizeof(inconsistent_frames));
 assert(read_vita_trader_model(model.data(),model.size(),damaged.data(),damaged.size(),vertices,indices,texture,target,positions,&seq));
 assert(!seq.ready&&!positions.empty()&&positions.capacity()==positions.size());
 assert(positions.size()/vertices.size()/3==120);
 for(float x:positions)assert(std::isfinite(x)&&std::abs(x)<20);
 // An oversized clip is rejected during planning, before allocating the bank.
 const uint32_t oversized_frames=10001;
 std::memcpy(damaged.data()+frame_offset,&oversized_frames,sizeof(oversized_frames));
 assert(read_vita_trader_model(model.data(),model.size(),damaged.data(),damaged.size(),vertices,indices,texture,target,positions,&seq));
 assert(!seq.ready&&positions.size()/vertices.size()/3==120);
 // The optional full sequence does not make incomplete animation data fatal.
 assert(read_vita_trader_model(model.data(),model.size(),nullptr,0,vertices,indices,texture,target,positions,&seq));
 assert(!seq.ready&&positions.empty()&&!vertices.empty());
 std::cout<<"Original trader body/head sequence, bounded positions, finite transforms and missing-animation fallback passed; texture="<<texture<<"\n";
}
