#include "vita_ogg_decoder.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include <chrono>
#include <iostream>
#include <cstring>
struct Source{FILE*f;uint64_t base,length,position=0;};
unsigned opened=0,closed=0;size_t maximum_read=0;
VitaMediaInput input(const std::string&name,uint64_t base,uint64_t length){
 FILE*f=fopen(name.c_str(),"rb");assert(f);assert(fseeko(f,off_t(base),SEEK_SET)==0);auto*s=new Source{f,base,length};++opened;
 VitaMediaOps ops={
  [](void*p,void*out,size_t n)->size_t{auto&s=*static_cast<Source*>(p);assert(n<=32768);maximum_read=std::max(maximum_read,n);
   n=size_t(std::min(uint64_t(n),s.length-s.position));const auto got=fread(out,1,n,s.f);s.position+=got;return got;},
  [](void*p,uint64_t pos)->bool{auto&s=*static_cast<Source*>(p);if(pos>s.length)return false;if(fseeko(s.f,off_t(s.base+pos),SEEK_SET))return false;s.position=pos;return true;},
  [](void*p){auto*s=static_cast<Source*>(p);fclose(s->f);delete s;++closed;}
 };return VitaMediaInput(s,ops,length);
}
int main(int argc,char**argv){
 assert(argc==3);std::filesystem::create_directories(argv[2]);std::ifstream manifest(argv[1]);assert(manifest);std::string line;unsigned videos=0;
 while(std::getline(manifest,line)){
  std::vector<std::string>fields;std::stringstream ss(line);std::string field;while(std::getline(ss,field,'\t'))fields.push_back(field);assert(fields.size()==10);
  const auto name=fields[0];unsigned count=0;uint64_t last=0,audio_count=0;
  const auto start=std::chrono::steady_clock::now();
  {
   VitaTheoraDecoder decoder;assert(decoder.open(input(fields[1],std::stoull(fields[2]),std::stoull(fields[3]))));
   const auto info=decoder.info();assert(info.width&&info.height&&info.fps_num&&info.fps_den);
   VitaYuvFrame frame;
   while(decoder.next(frame)){
    assert(frame.time_us>=last&&frame.width==info.width&&frame.height==info.height);if(!count)assert(frame.time_us==0);
    if(count==0||count==300){const auto path=std::filesystem::path(argv[2])/(name+"-"+std::to_string(count)+".yuv");
     std::ofstream out(path,std::ios::binary);for(const auto&plane:frame.planes)out.write((const char*)plane.data(),plane.size());}
    last=frame.time_us;++count;assert(count<40000);
   }
   if(decoder.failed())std::cerr<<name<<" error="<<decoder.error()<<"\n";
   assert(!decoder.failed()&&count>10);
   std::cout<<name<<" width="<<info.width<<" height="<<info.height<<" frames="<<count<<" last_us="<<last;
  }
  {
   VitaStereoVorbis audio;assert(audio.open(input(fields[4],std::stoull(fields[5]),std::stoull(fields[6])),input(fields[7],std::stoull(fields[8]),std::stoull(fields[9]))));
   int16_t pcm[1024];uint64_t energy=0;std::ofstream prefix(std::filesystem::path(argv[2])/(name+"-prefix.pcm"),std::ios::binary);
   for(;;){const auto n=audio.read(pcm,512);if(!n)break;
    if(audio_count<96000)prefix.write((const char*)pcm,n*4);audio_count+=n;
    for(unsigned i=0;i<n*2;++i)energy+=unsigned(std::abs(int(pcm[i])));
   }
   assert(!audio.failed()&&audio_count>4800&&energy>1000);
  }
  const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
  std::cout<<" audio48k_frames="<<audio_count<<" host_decode_us="<<us<<" max_read="<<maximum_read<<std::endl;
  assert(opened==closed);++videos;
 }
 assert(videos==13&&maximum_read<=32768&&opened==closed);
 // A truncated archive range must fail without reading bytes belonging to the next archive member.
 std::ifstream again(argv[1]);std::getline(again,line);std::vector<std::string>f;std::stringstream ss(line);
 while(std::getline(ss,line,'\t'))f.push_back(line);
 {
  VitaTheoraDecoder truncated;bool ready=truncated.open(input(f[1],std::stoull(f[2]),20000));
  VitaYuvFrame frame;if(ready)while(truncated.next(frame)){}
  assert(truncated.failed());
 }
 assert(opened==closed);
 puts("13 original archive ranges: full Theora, stereo Vorbis/resample, bounded reads, exact cleanup and truncated-range rejection passed");
}
