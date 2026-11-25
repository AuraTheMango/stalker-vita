#include "vita_pda.h"
#include "vita_ui_page_cache.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
#include <map>
#include <array>
#include <vector>
using GLuint=unsigned;using SceFontLibHandle=unsigned;using uint8_t=unsigned char;
constexpr unsigned GL_TEXTURE_2D=1,GL_RGBA=2,GL_UNSIGNED_BYTE=3,GL_TEXTURE_MIN_FILTER=4,GL_TEXTURE_MAG_FILTER=5,GL_NEAREST=6,GL_NO_ERROR=0;
unsigned fonts=0,next_texture=1,uploads=0;bool fail_font=false,fail_upload=false;
struct Text{unsigned w,h;std::string value;};
std::map<unsigned,Text>text;std::set<unsigned>deleted;
unsigned open_ui_font(unsigned&lib){++fonts;lib=1;return fail_font?0:1;}
void sceFontClose(unsigned){}void sceFontDoneLib(unsigned){}
unsigned texture(){++uploads;return fail_upload?0:next_texture++;}
void glDeleteTextures(size_t n,const unsigned*ids){for(size_t i=0;i<n;++i)if(ids[i])assert(deleted.insert(ids[i]).second);}
void glGenTextures(unsigned,unsigned*p){*p=texture();}
template<class...A>void glBindTexture(A...){}
template<class...A>void glTexImage2D(A...){}
template<class...A>void glTexParameteri(A...){}
unsigned glGetError(){return 0;}
struct TextImage{
 unsigned w,h;std::string value;
 TextImage(unsigned w,unsigned h):w(w),h(h){}
 int line(unsigned,const std::string&s,int,int baseline,int){value+=s+"\n";return baseline;}
 unsigned upload(bool){auto id=texture();if(id)text[id]={w,h,value};return id;}
};
unsigned upload_centered_label(unsigned,const char*s,unsigned w){auto id=texture();if(id)text[id]={w,32,s};return id;}
struct Quad{unsigned id;std::array<float,4>dest,color;};
struct VitaUiCanvas{
 mutable std::vector<Quad>quads;bool initialize(){return true;}void begin()const{quads.clear();}void end()const{}void release(){}
 void quad(unsigned id,const float(&d)[4],const float(&)[4],const float(&c)[4],float=0)const{
  assert(id&&!deleted.count(id));Quad q{id};for(unsigned i=0;i<4;++i){q.dest[i]=d[i];q.color[i]=c[i];}quads.push_back(q);
 }
};
#include "pda_class.inc"
#include "pda_impl.inc"
int main(int argc,char**argv){
 assert(argc==2);VitaPdaSnapshot s;s.equipment=s.door_open=s.wolf=s.scouts=s.cleared=true;s.flash=2;s.zone=3;s.story=7;
 auto doc=build_vita_pda_document(s,{{"PM","Original PM description"},{"Knife","Original knife description"}},std::string(1100,'x'));
 VitaPdaUI ui;assert(ui.open(doc));
 for(unsigned tab=0;tab<7;++tab){
  auto next=ui.navigation;next.tab=tab;assert(ui.show(next));const auto warmed_fonts=fonts,warmed_uploads=uploads;
  for(unsigned i=0;i<120;++i)ui.draw(true);
  assert(fonts==warmed_fonts&&uploads==warmed_uploads);
  bool selected=false;
  for(const auto&q:ui.m_canvas.quads){
   assert(q.dest[0]>=110.f/960-.0001f&&q.dest[0]+q.dest[2]<=812.f/960+.0001f);
   assert(q.dest[1]>=72.f/544-.0001f&&q.dest[1]+q.dest[3]<=469.f/544+.0001f);
   if(std::abs(q.dest[1]-98.f/544)<.0001f){assert(q.color[0]==1&&q.color[1]==.70f);selected=true;}
  }assert(selected);
  // Dump actual production rectangles and text payloads for visual inspection.
  std::ofstream out(std::string(argv[1])+"/tab"+std::to_string(tab)+".txt");
  for(const auto&q:ui.m_canvas.quads){
   out<<q.id<<" "<<q.dest[0]*960<<" "<<q.dest[1]*544<<" "<<q.dest[2]*960<<" "<<q.dest[3]*544;
   for(float c:q.color)out<<" "<<c;
   if(text.count(q.id)){const auto&t=text[q.id];std::string v=t.value;for(auto&c:v)if(c=='\n')c='~';out<<" TEXT "<<t.w<<" "<<t.h<<" "<<v;}
   out<<"\n";
  }
 }
 // Active cached page survives a cache miss and partial allocation failure.
 auto before=ui.navigation;auto title=ui.m_title;
 auto unseen=before;unseen.tab=0;unseen.rows[0]=4;
 fail_font=true;assert(!ui.show(unseen)&&ui.navigation.tab==before.tab&&ui.m_title==title);
 fail_font=false;fail_upload=true;assert(!ui.show(unseen)&&ui.m_title==title&&!deleted.count(title));
 fail_upload=false;assert(ui.show(unseen));
 const auto ready_fonts=fonts,ready_uploads=uploads;assert(ui.show(unseen));assert(fonts==ready_fonts&&uploads==ready_uploads);
 vita_language=1;assert(ui.open(build_vita_pda_document(s)));assert(ui.m_language==1);ui.draw(false);
 ui.release();assert(deleted.size()==next_texture-1);
 puts("Production PDA UI: seven tabs, original-bezel bounds, selected highlight, no uploads/font per draw, bounded cache, allocation failures, localization and cleanup passed");
}
