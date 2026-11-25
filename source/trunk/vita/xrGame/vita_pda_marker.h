#pragma once
#include <vector>
#include <cstdint>
#include <cstdlib>
// Asset-independent fallback: cyan location ring with a north-facing arrow.
inline std::vector<uint8_t> vita_pda_fallback_marker(){
 std::vector<uint8_t>rgba(32*32*4,0);
 for(int y=0;y<32;++y)for(int x=0;x<32;++x){
  const int dx=2*x-31,dy=2*y-31,r=dx*dx+dy*dy;
  const bool ring=r>=20*20&&r<=25*25;
  const bool arrow=y>=2&&y<=18&&std::abs(dx)<=y-1;
  if(!ring&&!arrow)continue;
  auto*p=&rgba[(y*32+x)*4];p[0]=ring?245:40;p[1]=ring?255:210;p[2]=255;p[3]=255;
 }
 return rgba;
}
