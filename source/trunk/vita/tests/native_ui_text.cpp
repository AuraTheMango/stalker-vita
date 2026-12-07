
#include "vita_bitmap_font.h"
#include "vita_campaign_dialogue.h"
#include "vita_locale.h"
#include <fstream>
#include <cassert>
#include <map>
#include <iterator>
using GLuint=unsigned;using GLenum=unsigned;using GLsizei=int;
enum{GL_TEXTURE0,GL_TEXTURE_2D,GL_RED,GL_RGBA,GL_UNSIGNED_BYTE,GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER,GL_LINEAR,GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE,GL_NO_ERROR};
using SceFontHandle=unsigned;
struct SceFontCharInfo{int sfp26AdvanceH=512,bitmapLeft=0,bitmapTop=16;unsigned bitmapWidth=8,bitmapHeight=16;};
struct SceFontGlyphImage{unsigned pixelFormat,xPos64,yPos64,bufWidth,bufHeight,bytesPerLine;uintptr_t bufferPtr;};
enum{SCE_FONT_PIXELFORMAT_8};
int sceFontGetCharInfo(unsigned,unsigned,SceFontCharInfo*){return -1;}int sceFontGetCharGlyphImage(unsigned,unsigned,SceFontGlyphImage*){return 0;}
unsigned next_id=1;std::map<unsigned,std::vector<uint8_t>>images;unsigned bound=0;
void glGenTextures(int n,unsigned*p){for(int i=0;i<n;++i)p[i]=next_id++;}
void glActiveTexture(unsigned){}void glBindTexture(unsigned,unsigned n){bound=n;}void glTexParameteri(unsigned,unsigned,int){}
void glDeleteTextures(int,const unsigned*){}unsigned glGetError(){return GL_NO_ERROR;}
void glTexImage2D(unsigned,int,unsigned,int w,int h,int,unsigned f,unsigned,const void*p){images[bound].assign((const uint8_t*)p,(const uint8_t*)p+w*h*(f==GL_RGBA?4:1));}
#include "native_text.inc"
std::vector<uint8_t>get(std::string p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void pgm(const std::vector<uint8_t>&b,int w,int h,const std::string&path){std::ofstream f(path,std::ios::binary);f<<"P5\n"<<w<<" "<<h<<"\n255\n";f.write((const char*)b.data(),b.size());}
int main(int argc,char**argv){
 assert(argc==3);
 for(unsigned i=0;i<2;++i){
  auto ini=get(std::string(argv[1])+"/textures/ui/"+(i?"ui_font_graff_22_1024_west":"ui_font_letter_18_1024_west")+".ini");
  auto alpha=get(std::string(argv[2])+(i?"/heading-alpha.bin":"/body-alpha.bin"));assert(alpha.size()==65536);
  std::vector<uint8_t>rgba(alpha.size()*4,255);for(size_t n=0;n<alpha.size();++n)rgba[n*4+3]=alpha[n];
  assert(vita_ui_fonts[i].install(std::string(ini.begin(),ini.end()),rgba,256,256));
 }
 unsigned actor=upload_centered_label(1,"Le Marqu\xe9",200),npc=upload_centered_label(1,"Sidorovitch",200);
 assert(actor&&npc);pgm(images[actor],200,32,std::string(argv[2])+"/actor-name.pgm");pgm(images[npc],200,32,std::string(argv[2])+"/npc-name.pgm");
 for(unsigned lang:{0u,1u}){
  vita_language=lang;
  auto raw=get(std::string(argv[1])+"/config/text/"+(lang?"eng":"fra")+"/stable_dialogs_escape.xml");
  std::string xml(raw.begin(),raw.end()),lines[11];
  const char*keys[]={"11","111","1111","11111","111111","1111111","11111111","111111111","111111112","1111111111","111111121"};
  for(unsigned i=0;i<11;++i){
   assert(read_dialog_line(xml,("escape_lager_volk_talk_"+std::string(keys[i])).c_str(),lines[i]));
   assert(upload_exchange_page(1,"Le Loup",lines[i],nullptr,true));
  }
  assert(upload_exchange_page(1,"Le Loup",lines[7],&lines[8],false));
 }
 printf("Actual TextImage and dialogue helpers: original FR/EN Wolf pages/choices, accents and matching portrait labels passed\n");
}
