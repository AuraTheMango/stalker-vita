#pragma once
#include <array>
#include <vector>
#include <string>
#include <sstream>
#include <cstdio>
#include <cstdint>
#include <algorithm>
struct VitaBitmapFont {
 struct Glyph{unsigned x=0,y=0,width=0;};
 std::array<Glyph,256>glyphs{};
 std::vector<uint8_t>alpha;
 unsigned width=0,height=0,line_height=0;
 bool install(const std::string&ini,const std::vector<uint8_t>&rgba,unsigned w,unsigned h){
  if(!w||!h||w>1024||h>1024||rgba.size()!=size_t(w)*h*4||ini.size()>32768)return false;
  VitaBitmapFont result;result.width=w;result.height=h;std::array<bool,256>seen{};bool section=false;
  std::istringstream input(ini);
  for(std::string line;std::getline(input,line);){
   if(line.find("[symbol_coords]")!=std::string::npos){section=true;continue;}
   if(!section)continue;
   if(line.find('[')!=std::string::npos)break;
   unsigned n=0,x=0,y=0,end=0,bottom=0;
   if(std::sscanf(line.c_str(),"height = %u",&n)==1){if(!n||n>64)return false;result.line_height=n;continue;}
   if(std::sscanf(line.c_str(),"%u = %u , %u , %u , %u",&n,&x,&y,&end,&bottom)==5){
    if(n>=256||seen[n]||end<x||end>w||y>h||bottom>h)return false;
    seen[n]=true;result.glyphs[n]={x,y,end-x};
   }
  }
  if(!result.line_height||!seen['?']||!result.glyphs['A'].width)return false;
  for(auto&g:result.glyphs)if(g.width&&g.y+result.line_height>h)return false;
  result.alpha.resize(size_t(w)*h);
  for(size_t i=0;i<result.alpha.size();++i)result.alpha[i]=rgba[i*4+3];
  if(std::none_of(result.alpha.begin(),result.alpha.end(),[](uint8_t a){return a!=0;}))return false;
  *this=std::move(result);return true;
 }
 bool ready()const{return !alpha.empty();}
 unsigned advance(unsigned char c)const{return glyphs[c].width?glyphs[c].width:glyphs['?'].width;}
 int measure(const std::string&text)const{
  int pen=0,best=0;for(unsigned char c:text){if(c=='\r')continue;if(c=='\n'){best=std::max(best,pen);pen=0;}else pen+=advance(c);}
  return std::max(best,pen);
 }
 int draw(const std::string&text,int left,int baseline,int right,std::vector<uint8_t>&out,int w,int h)const{
  if(!ready()||w<=0||h<=0||out.size()!=size_t(w)*h||right<=left)return baseline;
  int pen=left;const int step=std::max(25,int(line_height)+3);
  for(size_t i=0;i<text.size();){
   unsigned char c=text[i];
   if(c=='\r'){++i;continue;}
   if(c=='\n'){pen=left;baseline+=step;++i;continue;}
   if(c==' '||c=='\t'){if(pen!=left)pen+=advance(' ');++i;continue;}
   size_t end=i;int length=0;
   while(end<text.size()&&text[end]!=' '&&text[end]!='\t'&&text[end]!='\n'&&text[end]!='\r')length+=advance(uint8_t(text[end++]));
   if(pen>left&&pen+length>right){pen=left;baseline+=step;}
   for(;i<end;++i){
    c=uint8_t(text[i]);const auto&g=glyphs[c].width?glyphs[c]:glyphs['?'];
    if(pen>left&&pen+int(g.width)>right){pen=left;baseline+=step;}
    const int top=baseline-int(line_height);
    for(unsigned y=0;y<line_height;++y)for(unsigned x=0;x<g.width;++x){
     const int dx=pen+int(x),dy=top+int(y);
     if(dx>=std::max(0,left)&&dx<std::min(w,right)&&dy>=0&&dy<h)
      out[size_t(dy)*w+dx]=std::max(out[size_t(dy)*w+dx],alpha[size_t(g.y+y)*width+g.x+x]);
    }
    pen+=g.width;
   }
  }
  return baseline;
 }
};
inline std::array<VitaBitmapFont,2>vita_ui_fonts;
