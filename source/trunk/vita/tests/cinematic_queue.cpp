
#include "vita_cinematic_queue.h"
#include <cassert>
#include <thread>
#include <cstdio>
int main(){
 VitaYuvFrame frame;frame.allocate(8,8);
 for(unsigned p=0;p<3;++p)for(size_t i=0;i<frame.planes[p].size();++i)frame.planes[p][i]=uint8_t(i);
 const auto capacity=frame.planes[0].capacity();
 assert(!frame.crop_bottom(1)&&frame.height==8);assert(!frame.crop_bottom(8)&&frame.height==8);
 assert(frame.crop_bottom(2)&&frame.height==6&&frame.planes[0].size()==48&&frame.planes[1].size()==12);
 assert(frame.planes[0].capacity()==capacity&&frame.planes[0].back()==47&&frame.planes[1].back()==11);

 VitaCinematicQueue<4> queue;queue.allocate(32,16);
 for(unsigned i=0;i<3;++i){auto*f=queue.producer_slot();assert(f);f->time_us=i;queue.commit();}
 assert(!queue.producer_slot());assert(queue.front()->time_us==0&&queue.next()->time_us==1);
 for(unsigned i=0;i<3;++i){assert(queue.front()->time_us==i);queue.pop();}
 assert(!queue.front()&&!queue.next());
 constexpr unsigned count=100000;
 std::thread producer([&]{
  for(unsigned i=0;i<count;++i){
   VitaYuvFrame*f=nullptr;while(!(f=queue.producer_slot()))std::this_thread::yield();
   f->time_us=i;for(auto&p:f->planes)for(auto&v:p)v=uint8_t(i);queue.commit();
  }
 });
 for(unsigned i=0;i<count;++i){
  const VitaYuvFrame*f=nullptr;while(!(f=queue.front()))std::this_thread::yield();
  assert(f->time_us==i&&f->width==32&&f->height==16);
  for(auto&p:f->planes)for(auto v:p)assert(v==uint8_t(i));queue.pop();
 }
 producer.join();assert(!queue.front());
 puts("bounded frame queue: capacity/backpressure, order, wraparound and 100000 concurrent frames passed");
}
