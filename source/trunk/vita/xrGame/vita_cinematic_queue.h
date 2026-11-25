#pragma once
#include "vita_ogg_decoder.h"
#include <atomic>
template<size_t Slots=4>class VitaCinematicQueue {
 static_assert(Slots>=2);std::array<VitaYuvFrame,Slots>m_frames;
 std::atomic<unsigned>m_read{0},m_write{0};
public:
 void allocate(unsigned w,unsigned h){for(auto&f:m_frames)f.allocate(w,h);}
 VitaYuvFrame*producer_slot(){
  const unsigned w=m_write.load(std::memory_order_relaxed);
  return (w+1)%Slots==m_read.load(std::memory_order_acquire)?nullptr:&m_frames[w];
 }
 void commit(){m_write.store((m_write.load(std::memory_order_relaxed)+1)%Slots,std::memory_order_release);}
 const VitaYuvFrame*front()const{
  const unsigned r=m_read.load(std::memory_order_relaxed);return r==m_write.load(std::memory_order_acquire)?nullptr:&m_frames[r];
 }
 const VitaYuvFrame*next()const{
  const unsigned r=m_read.load(std::memory_order_relaxed),w=m_write.load(std::memory_order_acquire);
  const unsigned n=(r+1)%Slots;return r==w||n==w?nullptr:&m_frames[n];
 }
 void pop(){m_read.store((m_read.load(std::memory_order_relaxed)+1)%Slots,std::memory_order_release);}
};
