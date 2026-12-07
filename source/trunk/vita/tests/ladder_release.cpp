// This regression also compiles against the previous controller header.
#include "vita_ladder_motion.h"
#include "vita_cform_ground.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
int main(int argc,char**argv){
 assert(argc==2);const auto file=std::filesystem::path(argv[1])/"levels/l03u_agr_underground/level.cform";
 FILE*f=fopen(file.c_str(),"rb");assert(f);VitaCformGround g;
 auto read=[](void*p,void*out,size_t n){return fread(out,1,n,(FILE*)p)==n;};
 assert(g.load(read,f,std::filesystem::file_size(file),-78,-71,{},nullptr,true));fclose(f);
 float top=0;for(unsigned i=1;i<=4;++i)top+=VitaLadderMotion::distance(VitaLadderMotion::route[i-1],VitaLadderMotion::route[i]);
 VitaLadderMotion motion;assert(motion.begin(g,false,motion.route.front(),1.7f,0,1.57f));
 for(unsigned i=0;i<1800&&motion.progress()<top-.6f;++i)motion.update(1/30.f,1,false,true,true);
 bool exited=false;for(unsigned i=0;i<1200&&!exited;++i)exited=motion.update(1/30.f,0,false,true,true);
 if(!exited){printf("Reproduced: releasing at the upper rungs leaves controller active at %.3f\n",motion.progress());return 2;}
 printf("Upper rungs: released stick, pipe exit completed, controller detached at %.3f %.3f %.3f\n",motion.pose().feet[0],motion.pose().feet[1],motion.pose().feet[2]);
}
