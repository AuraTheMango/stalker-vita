#ifndef TRADER_SOURCE
#define TRADER_SOURCE "../xrGame/vita_trader_model.cpp"
#endif
#include TRADER_SOURCE
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
std::vector<uint8_t>read_file(const std::string&path){std::ifstream f(path,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==2);auto model=read_file(std::string(argv[1])+"/meshes/actors/trader/trader.ogf");
 auto motion=read_file(std::string(argv[1])+"/meshes/actors/trader_animation.omf");
 std::vector<VitaTraderVertex>v;std::vector<uint16_t>idx;std::string texture;float target[3]{};
 std::vector<float>combined;VitaTraderIntroSequence sequence;
 assert(read_vita_trader_model(model.data(),model.size(),motion.data(),motion.size(),v,idx,texture,target,combined,&sequence)&&sequence.ready);
 const Chunk root{model.data(),model.size()},animation{motion.data(),motion.size()};
 const char*names[]={"idle_2","spinka_idle","vstuplenie","idle"};
 for(unsigned clip=0;clip<4;++clip){
  std::vector<VitaTraderVertex>bind;std::vector<uint16_t>indices;std::string name;Chunk stream;Fvector head;
  assert(read_skin_mesh(find_chunk(find_chunk(root,9),0),true,bind,indices,name,stream));
  std::vector<float>reference;u32 source_frames=0;
  const auto body=find_named_motion(animation,names[clip]);
  const auto upper=clip==2?find_named_motion(animation,"vstuplenie_head"):body;
  assert(bake_animation(root,find_chunk(animation,15),upper,false,stream.data+8,64,bind,head,reference,true,
   &source_frames,2,nullptr,clip==2?body:Chunk{},clip==2,16u*1024u*1024u,"bip01_head",true));
  const size_t offset=sequence.clips[clip].first*v.size()*3;
  assert(reference.size()==sequence.clips[clip].count*v.size()*3);
  assert(std::equal(reference.begin(),reference.end(),combined.begin()+offset));
  float lo=100,hi=-100;for(size_t i=1;i<v.size()*3;i+=3){lo=std::min(lo,reference[i]);hi=std::max(hi,reference[i]);}
  std::cout<<"clip="<<names[clip]<<" fresh_bind_match=1 first_pose_height="<<hi-lo<<"\n";
 }
 puts("All four trader clips match independent fresh-bind skinning, including body/head overlay.");
}
