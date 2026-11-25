#pragma once
#include <cstdint>
#include <cstddef>
#include <memory>
#include <array>
#include <vector>
#include <utility>
struct VitaMediaOps {
 size_t(*read)(void*,void*,size_t)=nullptr;
 bool(*seek)(void*,uint64_t)=nullptr;
 void(*close)(void*)=nullptr;
};
// Owns one seekable file/range. Every codec read is bounded, including Vorbis callbacks.
class VitaMediaInput {
 void*m_handle=nullptr;VitaMediaOps m_ops{};uint64_t m_size=0,m_position=0;bool m_error=false;
public:
 VitaMediaInput()=default;
 VitaMediaInput(void*h,VitaMediaOps ops,uint64_t bytes):m_handle(h),m_ops(ops),m_size(bytes){}
 ~VitaMediaInput(){close();}
 VitaMediaInput(const VitaMediaInput&)=delete;VitaMediaInput&operator=(const VitaMediaInput&)=delete;
 VitaMediaInput(VitaMediaInput&&o)noexcept{*this=std::move(o);}
 VitaMediaInput&operator=(VitaMediaInput&&o)noexcept{
  if(this!=&o){close();m_handle=std::exchange(o.m_handle,nullptr);m_ops=o.m_ops;m_size=o.m_size;m_position=o.m_position;m_error=o.m_error;}return *this;
 }
 explicit operator bool()const{return m_handle&&m_ops.read&&m_ops.seek&&m_size&&m_size<=512u*1024u*1024u;}
 size_t read(void*,size_t);
 bool seek(uint64_t);
 uint64_t tell()const{return m_position;}uint64_t size()const{return m_size;}bool error()const{return m_error;}
 void close(){if(m_handle&&m_ops.close)m_ops.close(m_handle);m_handle=nullptr;m_size=m_position=0;}
};
using VitaMediaOpen=VitaMediaInput(*)(const char*relative);
struct VitaYuvFrame {
 unsigned width=0,height=0;uint64_t time_us=0;
 std::array<std::vector<uint8_t>,3>planes;
 void allocate(unsigned w,unsigned h){
  width=w;height=h;planes[0].resize(size_t(w)*h);planes[1].resize(size_t((w+1)/2)*((h+1)/2));planes[2].resize(planes[1].size());
 }
 // Trim known encoder padding from the owned planar frame, preserving allocation capacity.
 bool crop_bottom(unsigned rows){
  if(rows>=height||(rows&1))return false;
  height-=rows;planes[0].resize(size_t(width)*height);
  planes[1].resize(size_t((width+1)/2)*((height+1)/2));planes[2].resize(planes[1].size());return true;
 }
};
struct VitaTheoraInfo {unsigned width=0,height=0,fps_num=0,fps_den=0,aspect_num=1,aspect_den=1;};
class VitaTheoraDecoder {
 struct State;std::unique_ptr<State>m;
public:
 VitaTheoraDecoder();~VitaTheoraDecoder();
 VitaTheoraDecoder(const VitaTheoraDecoder&)=delete;VitaTheoraDecoder&operator=(const VitaTheoraDecoder&)=delete;
 bool open(VitaMediaInput);bool next(VitaYuvFrame&);void close();
 VitaTheoraInfo info()const;bool failed()const;const char*error()const;
};
class VitaVorbisDecoder {
 struct State;std::unique_ptr<State>m;
public:
 VitaVorbisDecoder();~VitaVorbisDecoder();
 bool open(VitaMediaInput);size_t read(float*,size_t);void close();
 unsigned rate()const;uint64_t samples()const;bool failed()const;const char*error()const;
};
class VitaStereoVorbis {
 struct Mono {
  VitaVorbisDecoder decoder;std::array<float,1024>buffer{};size_t index=0,available=0;
  uint64_t remaining=0;double phase=0,step=1;float current=0,next=0;
  float source();float sample();bool open(VitaMediaInput);
 };
 std::array<Mono,2>m;
public:
 bool open(VitaMediaInput left,VitaMediaInput right);
 size_t read(int16_t*stereo,size_t frames);
 bool failed()const{return m[0].decoder.failed()||m[1].decoder.failed();}
};
