
#include "vita_cform_ground.h"
#include "vita_campaign.h"
#include "vita_underground.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
bool load(VitaCformGround&g,std::filesystem::path p){
 FILE*f=fopen(p.c_str(),"rb");assert(f);
 bool r=g.load([](void*c,void*b,size_t n){return fread(b,1,n,(FILE*)c)==n;},f,std::filesystem::file_size(p),0,0,{},nullptr,true);fclose(f);return r;
}
int main(int argc,char**argv){
 setvbuf(stdout,nullptr,_IONBF,0);assert(argc==2);auto root=std::filesystem::path(argv[1]);
 for(unsigned zone:{2u,3u,4u}){
  VitaCformGround g;assert(load(g,root/"levels"/vita_campaign_zones[zone].directory/"level.cform"));
  for(const auto&e:vita_zone_exits)if(e.to==zone){
   auto p=e.arrival;float y=p[1];const bool floor=g.height_at(p[0],p[2],y,3.f,30.f,y);
   printf("Arrival %u->%u %.3f %.3f %.3f floor=%d actual=%.3f\n",e.from,e.to,p[0],p[1],p[2],floor,y);
   assert(floor);const float origin[]={p[0],y+.1f,p[2]},up[]={0,1,0};
   assert(!g.blocks_ray(origin,up,1.7f));
  }
  if(zone==3){
   VitaUnderground u;assert(u.restore({},g));
   for(unsigned i=0;i<2;++i){
    const auto&p=u.saved.position[i];printf("Mutant %u floor %.3f %.3f %.3f\n",i,p[0],p[1],p[2]);
    assert(std::abs(p[1]-vita_mutant_spawns[i][1])<1.f);
   }
  }
  if(zone==2){
   unsigned visible=0;const auto&t=vita_institute_documents;
   for(int x=-8;x<=8;++x)for(int z=-8;z<=8;++z){
    const float px=t[0]+x*.25f,pz=t[2]+z*.25f;float y=t[1]-.7f;
    if(!g.height_at(px,pz,y,1.f,1.f,y)||std::abs(y-t[1])>2)continue;
    const float eye[]={px,y+1.7f,pz},dx=t[0]-px,dy=t[1]-eye[1],dz=t[2]-pz;
    const float n=std::sqrt(dx*dx+dy*dy+dz*dz),ray[]={dx/n,dy/n,dz/n};
    if(n>0&&!g.blocks_ray(eye,ray,std::max(0.f,n-.15f)))++visible;
   }
   printf("Documents: %u visible pickup positions on original collision\n",visible);assert(visible);
  }
  if(zone==4){
   const auto&t=vita_campaign_zones[4].allies[0];unsigned visible=0;
   for(int x=-12;x<=12;++x)for(int z=-12;z<=12;++z){
    const float px=t[0]+x*.25f,pz=t[2]+z*.25f;float y=t[1];
    if(!g.height_at(px,pz,y,.8f,.8f,y))continue;
    if(std::hypot(px-t[0],pz-t[2])>3.2f)continue;
    const float eye[]={px,y+1.7f,pz},dx=t[0]-px,dy=t[1]+1.45f-eye[1],dz=t[2]-pz;
    const float n=std::sqrt(dx*dx+dy*dy+dz*dz),ray[]={dx/n,dy/n,dz/n};
    if(!g.blocks_ray(eye,ray,std::max(0.f,n-.1f)))++visible;
   }
   printf("Barkeep: %u visible dialogue positions\n",visible);assert(visible);
  }
 }
}
