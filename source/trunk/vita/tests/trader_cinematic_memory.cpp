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
 assert(argc==4);auto model=read(std::string(argv[1])+"/meshes/actors/trader/trader.ogf");
 auto motion=read(std::string(argv[1])+"/meshes/actors/trader_animation.omf");
 budget=std::strtoul(argv[2],nullptr,10)*1024u*1024u;
 {
  std::vector<VitaTraderVertex>v;std::vector<uint16_t>i;std::string texture;float head[3]{};
  std::vector<float>positions;VitaTraderIntroSequence sequence;
  tracking=true;
  try{assert(read_vita_trader_model(model.data(),model.size(),motion.data(),motion.size(),v,i,texture,head,positions,&sequence));}
  catch(const std::bad_alloc&){tracking=false;std::cout<<"allocation_rejected largest="<<largest<<" peak="<<peak<<" budget="<<budget<<"\n";return 2;}
  tracking=false;assert(sequence.ready);
  std::cout<<"position_bytes="<<positions.size()*sizeof(float)<<" capacity_bytes="<<positions.capacity()*sizeof(float)
   <<" peak_parser_heap="<<peak<<" largest_allocation="<<largest<<" budget="<<budget<<"\n";
  if(budget<=32u*1024u*1024u){assert(peak<26u*1024u*1024u);assert(positions.capacity()==positions.size());}
  std::ofstream out(argv[3],std::ios::binary);assert(out);out.write(reinterpret_cast<const char*>(positions.data()),positions.size()*sizeof(float));
 }
 assert(live==0);
}
