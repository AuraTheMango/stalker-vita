#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <limits>
using GLuint=unsigned;using GLint=int;
enum{GL_DEPTH_TEST,GL_TEXTURE0,GL_ARRAY_BUFFER,GL_FLOAT,GL_FALSE,GL_SCISSOR_BOX,GL_SCISSOR_TEST};
bool scissor=false;std::array<int,4>clip={1,2,3,4};unsigned scissor_calls=0;
void glDisable(int a){if(a==GL_SCISSOR_TEST)scissor=false;}void glEnable(int a){if(a==GL_SCISSOR_TEST)scissor=true;}
void glActiveTexture(int){}void glUniform1i(int,int){}void glBindBuffer(int,int){}
void glVertexAttribPointer(int,int,int,int,int,void*){}void glEnableVertexAttribArray(int){}
void glGetIntegerv(int,int*p){std::copy(clip.begin(),clip.end(),p);}
bool glIsEnabled(int){return scissor;}
void glScissor(int x,int y,int w,int h){clip={x,y,w,h};++scissor_calls;}
struct Texture{unsigned id;unsigned handle()const{return id;}};
class VitaHud{
public:
 struct Rect{float x,y,width,height;};
 struct Quad{unsigned texture;Rect rect;std::array<int,4>clip;bool clipped;float cosine,sine;std::array<float,3>uv_x,uv_y;};
 mutable std::vector<Quad>quads;
 Texture map{1},pda_frame{2},cursor{3},compass{4},player_spot{5},player_heading{6},player_fallback{7};
 unsigned m_quad=1,m_texture=0,m_position=0;
 float map_bounds[4]={-100,-100,100,100};
 struct Program{void use()const{}}m_program;
 void draw_pda(const float*,float,const float*,bool=true,float=1,float=.5f,float=.5f)const;
 void sprite(unsigned id,const Rect&r,const float(&ux)[3],const float(&uy)[3],float cosine,float sine,const float(&)[4])const{
  for(float n:{r.x,r.y,r.width,r.height})assert(std::isfinite(n));
  quads.push_back({id,r,clip,scissor,cosine,sine,{ux[0],ux[1],ux[2]},{uy[0],uy[1],uy[2]}});
 }
};
#include "pda_map.inc"
int main(){
 VitaHud hud;float eye[]={50,1.7f,-50},objective[]={-75,0,75};
 for(bool previous:{false,true})for(float zoom:{1.f,2.f,4.f}){
  clip={1,2,3,4};scissor=previous;hud.quads.clear();
  hud.draw_pda(eye,1,objective,true,zoom,.75f,.75f);
  assert(scissor==previous&&(clip==std::array<int,4>{1,2,3,4}));
  assert(hud.quads.size()==5&&hud.quads[0].texture==2);
  for(unsigned i=1;i<5;++i){assert(hud.quads[i].clipped&&(hud.quads[i].clip==std::array<int,4>{110,109,702,295}));}
  
  assert(hud.quads[3].texture==5&&hud.quads[4].texture==6);
  const float half=.5f/zoom,c=std::clamp(.75f,half,1-half);
  for(unsigned i=3;i<5;++i){
   const auto&r=hud.quads[i].rect;assert(r.width==36&&r.height==36);
   assert(hud.quads[i].uv_x[0]==60.f/64&&hud.quads[i].uv_x[2]==2.f/64);
   assert(hud.quads[i].uv_y[1]==60.f/64&&hud.quads[i].uv_y[2]==2.f/64);
   assert(std::abs(r.x+18-(461+(.75f-c)*295*zoom))<.01f);
   assert(std::abs(r.y+18-(287.5f+(.75f-c)*295*zoom))<.01f);
   assert(r.x>=110&&r.x+36<=812&&r.y>=140&&r.y+36<=435);
  }
  const auto&r=hud.quads[1].rect;assert(std::abs(r.width-295*zoom)<.01f&&std::abs(r.height-295*zoom)<.01f);
 }

 for(float yaw:{0.f,1.5707963f,3.1415926f,4.712389f}){
  hud.quads.clear();hud.draw_pda(eye,yaw,eye,true,4,.75f,.75f);
  const auto&heading=hud.quads.back();assert(heading.texture==6);
  assert(std::abs(heading.cosine-cosf(yaw))<.0001f&&std::abs(heading.sine-sinf(yaw))<.0001f);
 }
 hud.player_spot.id=hud.player_heading.id=0;hud.quads.clear();hud.draw_pda(eye,0,objective,true);
 assert(hud.quads.size()==4&&hud.quads.back().texture==7&&hud.quads.back().rect.width==32);
 hud.player_fallback.id=0;hud.quads.clear();hud.draw_pda(eye,0,objective,true);
 assert(hud.quads.back().texture==3&&hud.quads.back().rect.width==28);
 hud.quads.clear();auto calls=scissor_calls;hud.draw_pda(eye,0,nullptr,false);
 assert(hud.quads.size()==1&&scissor_calls==calls);
 hud.map_bounds[2]=-100;hud.quads.clear();hud.draw_pda(eye,0,nullptr,true);
 assert(hud.quads.size()==1);
 hud.map_bounds[2]=std::numeric_limits<float>::infinity();hud.quads.clear();hud.draw_pda(eye,0,nullptr,true);assert(hud.quads.size()==1);
 hud.map_bounds[2]=100;hud.map.id=0;hud.quads.clear();hud.draw_pda(eye,0,nullptr,true);
 assert(hud.quads.size()==1);
 puts("Player marker original/fallback, zoom position, foreground ordering, clockwise heading; production PDA map: original frame, aspect/zoom, marker clipping, restored GL scissor, other tabs and absent/invalid map passed");
}
