// Peak heap regression for the full original Sidorovitch sequence.
// Global allocation accounting intentionally includes only allocations inside the parser.
#include "vita_trader_model.h"
#include <atomic>
#include <cassert>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <fstream>
#include <iterator>
#include <iostream>
#include <algorithm>
namespace {
struct alignas(std::max_align_t) Header{size_t size;bool tracked;};
bool tracking=false;size_t live=0,peak=0,largest=0,budget=128u*1024u*1024u;
}
void*operator new(size_t n){
 if(tracking){largest=std::max(largest,n);if(n>budget||live>budget-n)throw std::bad_alloc();}
 auto*h=static_cast<Header*>(std::malloc(sizeof(Header)+(n?n:1)));if(!h)throw std::bad_alloc();
 h->size=n;h->tracked=tracking;if(tracking){live+=n;peak=std::max(peak,live);}return h+1;
}
void*operator new[](size_t n){return ::operator new(n);}
void operator delete(void*p)noexcept{if(p){auto*h=static_cast<Header*>(p)-1;if(h->tracked)live-=h->size;std::free(h);}}
void operator delete[](void*p)noexcept{::operator delete(p);}
void operator delete(void*p,size_t)noexcept{::operator delete(p);}
void operator delete[](void*p,size_t)noexcept{::operator delete(p);}
std::vector<uint8_t>read(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==2);const std::string base=argv[1];
 const char*paths[]={"pm/wpn_pm_hud.ogf","knife/wpn_knife_hud.ogf","bm_16/wpn_bm-16_hud.ogf","ak74/wpn_ak74_hud.ogf","grenade/wpn_rgd_5_hud.ogf","grenade/wpn_f_1_hud.ogf"};
 budget=32u*1024u*1024u;
 for(unsigned k=0;k<6;++k){
  auto model=read(base+"/"+paths[k]);peak=largest=0;assert(live==0);
  {
   std::vector<VitaWeaponHudMesh>parts;VitaWeaponClips clips{};
   const bool gun=k==0||k==2||k==3;const unsigned kind=k==2?2:k==3?3:k>=4?4:0;
   tracking=true;
   try{assert(read_vita_weapon_hud(model.data(),model.size(),gun,parts,clips,kind,gun));}
   catch(const std::bad_alloc&){tracking=false;std::cout<<paths[k]<<" allocation_rejected largest="<<largest<<" peak="<<peak<<"\n";return 2;}
   tracking=false;
   size_t bytes=0;
   for(const auto&part:parts){bytes+=part.positions.size()*sizeof(float);assert(part.positions.size()==part.positions.capacity());}
   assert(clips[size_t(VitaWeaponClip::Draw)].source_frames);
   assert(peak<=budget);
   std::cout<<paths[k]<<" position_bytes="<<bytes<<" peak_parser_heap="<<peak<<" largest_allocation="<<largest
    <<" draw_frames="<<clips[size_t(VitaWeaponClip::Draw)].source_frames<<"\n";
  }
  assert(live==0);
 }
}
