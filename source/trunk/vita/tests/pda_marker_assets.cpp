#include "vita_gl_texture.h"
#include "vita_pda_marker.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
#include <set>
unsigned next_id=1;std::set<unsigned>live;std::vector<uint8_t>uploaded;
void glBindTexture(GLenum,GLuint){}void glTexParameteri(GLenum,GLenum,GLint){}
void glGenTextures(GLsizei n,GLuint*ids){for(int i=0;i<n;++i){ids[i]=next_id++;live.insert(ids[i]);}}
void glDeleteTextures(GLsizei n,const GLuint*ids){for(int i=0;i<n;++i)if(ids[i])assert(live.erase(ids[i])==1);}
GLenum glGetError(){return 0;}
void glTexImage2D(GLenum,GLint,GLint,GLsizei w,GLsizei h,GLint,GLenum,GLenum,const void*p){
 uploaded.assign(static_cast<const uint8_t*>(p),static_cast<const uint8_t*>(p)+w*h*4);
}
std::vector<uint8_t>read(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
unsigned visible(const std::vector<uint8_t>&rgba){unsigned n=0;for(size_t i=3;i<rgba.size();i+=4)n+=rgba[i]>0;return n;}
int main(int argc,char**argv){
 assert(argc==2);auto original=read(std::string(argv[1])+"/textures/ui/ui_common.dds");
 for(unsigned x:{728u,792u}){
  VitaGLTexture t;VitaDDSRegion region{1024,x,392,64,64};
  assert(t.initialize_dds_region(original.data(),original.size(),16384,region));
  assert(t.handle()&&uploaded.size()==16384&&visible(uploaded)>100);
  // The player's centre is nontransparent in the circular spot.
  if(x==728)assert(uploaded[(32*64+32)*4+3]>0);
  std::cout<<"Original ui_common crop x="<<x<<" visible="<<visible(uploaded)<<" bytes="<<t.uploaded_size()<<"\n";
 }
 assert(live.empty());
 auto small=read(std::string(argv[1])+"/textures/ui/ui_hud_map_arrow.dds");VitaDecodedDDS old;
 assert(vita_decode_dds(small.data(),small.size(),4096,32,old));
 std::cout<<"Old minimap compass alpha pixels="<<visible(old.rgba)<<" at32; rendered at16px in previous PDA\n";
 auto fallback=vita_pda_fallback_marker();assert(fallback.size()==4096&&visible(fallback)>200);
 VitaDecodedDDS image;image.width=image.height=32;image.rgba=fallback;
 {VitaGLTexture t;assert(t.upload_dds(image)&&uploaded==fallback);}
 assert(live.empty());std::cout<<"Independent fallback visible="<<visible(fallback)<<" texture cleanup passed\n";
}
