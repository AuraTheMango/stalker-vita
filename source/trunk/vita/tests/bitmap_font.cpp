
#include "vita_gl_texture.h"
#include "vita_bitmap_font.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
void glBindTexture(GLenum,GLuint){}void glTexParameteri(GLenum,GLenum,GLint){}
void glGenTextures(GLsizei n,GLuint*p){for(int i=0;i<n;++i)p[i]=i+1;}void glDeleteTextures(GLsizei,const GLuint*){}
GLenum glGetError(){return 0;}void glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*){}
std::vector<uint8_t>get(std::string p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==3);
 for(const char*name:{"ui_font_letter_18_1024_west","ui_font_graff_22_1024_west"}){
  std::string base=std::string(argv[1])+"/textures/ui/"+name;
  auto ini=get(base+".ini"),dds=get(base+".dds");VitaDecodedDDS image;
  assert(vita_decode_dds(dds.data(),dds.size(),1024*1024,512,image));
  VitaBitmapFont font;assert(font.install(std::string(ini.begin(),ini.end()),image.rgba,image.width,image.height));
  {std::ofstream f(std::string(argv[2])+(std::string(name).find("letter")!=std::string::npos?"/body-alpha.bin":"/heading-alpha.bin"),std::ios::binary);
   f.write(reinterpret_cast<const char*>(font.alpha.data()),font.alpha.size());}
  std::vector<uint8_t>alpha(600*180);
  assert(font.draw("Sidorovitch\nDescription : \xe9tat, br\xfb" "lure, d\xe9" "charge.",12,30,580,alpha,600,180)>30);
  const auto pixels=std::count_if(alpha.begin(),alpha.end(),[](uint8_t a){return a>0;});assert(pixels>200);
  assert(font.measure("Sidorovitch")<200&&font.measure("Le Marqu\xe9")<200);
  assert(font.measure("\xe9")>0&&font.measure("\xe7")>0);
  assert(font.draw(std::string(500,'W'),5,25,90,alpha,600,180)>100);
  auto invalid=std::string(ini.begin(),ini.end())+"\n999 = 0,0,5,20\n";
  VitaBitmapFont bad;assert(!bad.install(invalid,image.rgba,image.width,image.height));
  // Original font bitmap, not a desktop replacement, retained for visual inspection.
  std::string path=std::string(argv[2])+"/"+name+".pgm";std::ofstream out(path,std::ios::binary);
  out<<"P5\n600 180\n255\n";out.write(reinterpret_cast<const char*>(alpha.data()),alpha.size());
  printf("%s: native DDS/INI, accents, matching measures, explicit newlines, bounded long words; %zu pixels\n",name,size_t(pixels));
 }
}
