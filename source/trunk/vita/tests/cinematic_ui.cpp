#include "vita_cinematic_state.h"
#include <vector>
#include <array>
#include <set>
#include <cassert>
#include <cmath>
#include <cstdio>
using GLuint=unsigned;using SceFontLibHandle=unsigned;
bool fail_font=false,fail_upload=false;unsigned next_id=1,language=0;std::set<unsigned>live;
unsigned open_ui_font(unsigned&lib){lib=1;return fail_font?0:1;}
void sceFontClose(unsigned){}void sceFontDoneLib(unsigned){}
GLuint upload_centered_label(unsigned,const char*,unsigned){if(fail_upload)return 0;live.insert(next_id);return next_id++;}
void glDeleteTextures(size_t count,const unsigned*ids){for(size_t i=0;i<count;++i)if(ids[i])assert(live.erase(ids[i])==1);}
const char*vita_text(const char*f,const char*e){return language?e:f;}
struct Quad{GLuint id;float red;};
struct Canvas{
 mutable std::vector<Quad>quads;bool initialize(){return true;}void release(){}
 void begin()const{quads.clear();}void end()const{}
 void quad(GLuint id,const float(&d)[4],const float(&u)[4],const float(&c)[4],float=0)const{
  assert(id);for(unsigned i=0;i<4;++i){assert(std::isfinite(d[i])&&u[i]>=0&&u[i]<=1);}
  assert(d[0]>=0&&d[1]>=0&&d[0]+d[2]<=1.001f&&d[1]+d[3]<=1.001f);quads.push_back({id,c[0]});
 }
};
struct VitaGLDevice{unsigned begins=0,presents=0;void begin_frame(float,float,float){++begins;}void present(){++presents;}};
struct VitaGLTexture{unsigned handle()const{return 1000;}};
class VitaCinemaMenu{public:
 bool initialize();void release();void draw(VitaGLDevice&,const VitaGLTexture&,unsigned,bool)const;
 Canvas m_canvas;GLuint m_title=0,m_hint=0,m_error=0;std::array<GLuint,vita_cinematics.size()>m_labels{};
};
#include "cinematic_ui.inc"
int main(){
 for(language=0;language<2;++language){
  VitaCinemaMenu ui;assert(ui.initialize());VitaGLDevice graphics;VitaGLTexture background;
  for(unsigned selected=0;selected<13;++selected)for(bool error:{false,true}){
   unsigned before=graphics.presents;ui.draw(graphics,background,selected,error);assert(graphics.presents==before+1);
   unsigned entries=0,highlight=0;
   for(const auto&q:ui.m_canvas.quads)for(unsigned i=0;i<ui.m_labels.size();++i)if(q.id==ui.m_labels[i]){
    ++entries;assert(i/6==selected/6);highlight+=q.red==1.f;
   }
   assert(entries==(selected<12?6:1)&&highlight==1);
  }ui.release();ui.release();assert(live.empty());
  auto hint=prepare_vita_movie_hint(true);assert(hint);glDeleteTextures(1,&hint);
  fail_font=true;assert(!ui.initialize());ui.release();fail_font=false;
  fail_upload=true;assert(!ui.initialize());ui.release();fail_upload=false;assert(live.empty());
 }
 puts("Cinematic gallery: 13 entries, pages/selection, French/English labels, error view, one present, bounds/UVs, allocation failure and exact cleanup passed");
}
