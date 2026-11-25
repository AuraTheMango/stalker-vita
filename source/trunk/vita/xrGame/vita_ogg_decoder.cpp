#include "vita_ogg_decoder.h"
#include <ogg/ogg.h>
#include <theora/theoradec.h>
#include <vorbis/vorbisfile.h>
#include <algorithm>
#include <cstring>
#include <limits>
#include <cmath>
size_t VitaMediaInput::read(void*dst,size_t bytes){
 if(!m_handle||!dst||m_position>m_size)return 0;
 bytes=size_t(std::min(uint64_t(std::min(bytes,size_t(32768))),m_size-m_position));
 if(!bytes)return 0;const size_t n=m_ops.read(m_handle,dst,bytes);
 if(n>bytes){m_error=true;return 0;}m_position+=n;
 if(!n&&m_position<m_size)m_error=true;
 return n;
}
bool VitaMediaInput::seek(uint64_t offset){
 if(!m_handle||offset>m_size)return false;
 if(!m_ops.seek(m_handle,offset)){m_error=true;return false;}m_position=offset;return true;
}
struct VitaTheoraDecoder::State {
 VitaMediaInput input;ogg_sync_state sync{};ogg_stream_state stream{};
 th_info info{};th_comment comments{};th_setup_info*setup=nullptr;th_dec_ctx*decoder=nullptr;
 bool selected=false,eos=false,bad=false;int serial=0;uint64_t frames=0;
 size_t pending=0;const char*message="";
 State(){ogg_sync_init(&sync);th_info_init(&info);th_comment_init(&comments);}
 ~State(){if(decoder)th_decode_free(decoder);if(setup)th_setup_free(setup);
  if(selected)ogg_stream_clear(&stream);th_comment_clear(&comments);th_info_clear(&info);ogg_sync_clear(&sync);}
 bool fail(const char*text){bad=true;message=text;return false;}
 bool page(ogg_page&out){
  for(;;){
   const int ready=ogg_sync_pageout(&sync,&out);
   if(ready==1)return true;if(ready<0)return fail("invalid Ogg page/CRC");
   char*buffer=ogg_sync_buffer(&sync,32768);if(!buffer)return fail("Ogg buffer allocation");
   const auto n=input.read(buffer,32768);if(!n){if(input.error()||!eos)fail("truncated Ogg stream");return false;}
   if(ogg_sync_wrote(&sync,long(n))<0)return fail("Ogg write");
  }
 }
 bool packet(ogg_packet&out){
  for(;;){
   const int ready=ogg_stream_packetout(&stream,&out);
   if(ready==1){pending=0;return true;}if(ready<0)return fail("invalid Ogg packet");
   if(eos)return false;
   ogg_page p{};if(!page(p))return false;
   if(ogg_page_serialno(&p)!=serial)continue;
   pending+=size_t(p.body_len);if(pending>4u*1024u*1024u)return fail("oversized Ogg packet");
   if(ogg_stream_pagein(&stream,&p)<0)return fail("invalid Theora page");
   eos=ogg_page_eos(&p)!=0;
  }
 }
};
VitaTheoraDecoder::VitaTheoraDecoder()=default;VitaTheoraDecoder::~VitaTheoraDecoder()=default;
void VitaTheoraDecoder::close(){m.reset();}
bool VitaTheoraDecoder::open(VitaMediaInput input){
 m.reset(new State);m->input=std::move(input);
 if(!m->input)return m->fail("video source unavailable");
 unsigned headers=0;
 while(!m->selected){
  ogg_page page{};if(!m->page(page))return false;
  if(!ogg_page_bos(&page))return m->fail("Theora BOS missing");
  ogg_stream_state candidate{};ogg_stream_init(&candidate,ogg_page_serialno(&page));ogg_stream_pagein(&candidate,&page);
  ogg_packet packet{};const bool found=ogg_stream_packetout(&candidate,&packet)==1&&th_decode_headerin(&m->info,&m->comments,&m->setup,&packet)>0;
  if(found){m->stream=candidate;m->selected=true;m->serial=ogg_page_serialno(&page);headers=1;}
  else{ogg_stream_clear(&candidate);th_info_clear(&m->info);th_info_init(&m->info);th_comment_clear(&m->comments);th_comment_init(&m->comments);}
 }
 while(headers<3){ogg_packet p{};if(!m->packet(p)||th_decode_headerin(&m->info,&m->comments,&m->setup,&p)<=0)return m->fail("invalid Theora headers");++headers;}
 const auto&i=m->info;
 if(!i.pic_width||!i.pic_height||i.frame_width>1024||i.frame_height>768||
  i.pic_width>i.frame_width||i.pic_height>i.frame_height||i.pic_x+i.pic_width>i.frame_width||i.pic_y+i.pic_height>i.frame_height||
  i.pixel_fmt!=TH_PF_420||!i.fps_numerator||!i.fps_denominator||
  double(i.fps_numerator)/i.fps_denominator>120)return m->fail("unsupported Theora format");
 m->decoder=th_decode_alloc(&m->info,m->setup);th_setup_free(m->setup);m->setup=nullptr;
 if(!m->decoder)return m->fail("Theora allocation");
 int postprocess=0;th_decode_ctl(m->decoder,TH_DECCTL_SET_PPLEVEL,&postprocess,sizeof(postprocess));
 return true;
}
bool VitaTheoraDecoder::next(VitaYuvFrame&out){
 if(!m||!m->decoder||m->bad)return false;
 ogg_packet packet{};if(!m->packet(packet))return false;
 ogg_int64_t granule=-1;
 if(th_decode_packetin(m->decoder,&packet,&granule)<0)return m->fail("Theora decode");
 th_ycbcr_buffer planes;if(th_decode_ycbcr_out(m->decoder,planes)<0)return m->fail("Theora output");
 const auto&i=m->info;out.allocate(i.pic_width,i.pic_height);
 auto frame=granule>=0?th_granule_frame(m->decoder,granule):ogg_int64_t(m->frames);
 if(frame<0)frame=ogg_int64_t(m->frames);
 out.time_us=uint64_t(frame)*1000000u*i.fps_denominator/i.fps_numerator;++m->frames;
 for(unsigned p=0;p<3;++p){
  const unsigned shift=p?1:0,w=(i.pic_width+shift)>>shift,h=(i.pic_height+shift)>>shift;
  const unsigned x=i.pic_x>>shift,y=i.pic_y>>shift;
  if(planes[p].stride<=0||x+w>unsigned(planes[p].width)||y+h>unsigned(planes[p].height))return m->fail("invalid Theora planes");
  for(unsigned row=0;row<h;++row)std::memcpy(out.planes[p].data()+size_t(row)*w,planes[p].data+size_t(row+y)*planes[p].stride+x,w);
 }return true;
}
VitaTheoraInfo VitaTheoraDecoder::info()const{
 if(!m)return {};const auto&i=m->info;
 return {i.pic_width,i.pic_height,i.fps_numerator,i.fps_denominator,i.aspect_numerator?i.aspect_numerator:1,i.aspect_denominator?i.aspect_denominator:1};
}
bool VitaTheoraDecoder::failed()const{return !m||m->bad;}const char*VitaTheoraDecoder::error()const{return m?m->message:"not open";}
struct VitaVorbisDecoder::State {
 VitaMediaInput input;OggVorbis_File file{};bool opened=false,bad=false;unsigned rate=0;uint64_t samples=0;const char*message="";
 ~State(){if(opened)ov_clear(&file);}
 static size_t read_cb(void*dst,size_t size,size_t n,void*user){
  if(!size||n>SIZE_MAX/size)return 0;return static_cast<State*>(user)->input.read(dst,size*n)/size;
 }
 static int seek_cb(void*user,ogg_int64_t offset,int origin){
  auto&in=static_cast<State*>(user)->input;
  if(in.size()>uint64_t(INT64_MAX)||in.tell()>uint64_t(INT64_MAX))return -1;
  const int64_t base=origin==SEEK_SET?0:origin==SEEK_CUR?int64_t(in.tell()):origin==SEEK_END?int64_t(in.size()):-1;
  if(base<0||(offset<0&&offset<-base)||(offset>0&&offset>INT64_MAX-base))return -1;
  return in.seek(uint64_t(base+offset))?0:-1;
 }
 static long tell_cb(void*user){return long(static_cast<State*>(user)->input.tell());}
};
VitaVorbisDecoder::VitaVorbisDecoder()=default;VitaVorbisDecoder::~VitaVorbisDecoder()=default;
void VitaVorbisDecoder::close(){m.reset();}
bool VitaVorbisDecoder::open(VitaMediaInput input){
 m.reset(new State);m->input=std::move(input);
 if(!m->input){m->bad=true;m->message="audio source unavailable";return false;}
 const ov_callbacks callbacks={State::read_cb,State::seek_cb,nullptr,State::tell_cb};
 if(ov_open_callbacks(m.get(),&m->file,nullptr,0,callbacks)<0){m->bad=true;m->message="Vorbis headers";return false;}
 m->opened=true;const auto*info=ov_info(&m->file,-1);const auto count=ov_pcm_total(&m->file,-1);
 if(!info||info->channels!=1||info->rate<8000||info->rate>96000||count<=0||count>int64_t(info->rate)*3600){
  m->bad=true;m->message="unsupported Vorbis format";return false;
 }
 m->rate=unsigned(info->rate);m->samples=uint64_t(count);return true;
}
size_t VitaVorbisDecoder::read(float*dst,size_t wanted){
 if(!m||!m->opened||m->bad||!dst)return 0;
 float**pcm=nullptr;int section=0;const long n=ov_read_float(&m->file,&pcm,int(std::min(wanted,size_t(4096))),&section);
 if(n<0||m->input.error()){m->bad=true;m->message="Vorbis decode";return 0;}
 for(long i=0;i<n;++i)if(!std::isfinite(pcm[0][i])){m->bad=true;m->message="nonfinite Vorbis sample";return 0;}
 if(n)std::memcpy(dst,pcm[0],size_t(n)*sizeof(float));return size_t(n);
}
unsigned VitaVorbisDecoder::rate()const{return m?m->rate:0;}uint64_t VitaVorbisDecoder::samples()const{return m?m->samples:0;}
bool VitaVorbisDecoder::failed()const{return !m||m->bad;}const char*VitaVorbisDecoder::error()const{return m?m->message:"not open";}
float VitaStereoVorbis::Mono::source(){
 if(index==available){available=decoder.read(buffer.data(),buffer.size());index=0;if(!available)return 0;}
 return buffer[index++];
}
bool VitaStereoVorbis::Mono::open(VitaMediaInput in){
 if(!decoder.open(std::move(in)))return false;
 index=available=0;phase=0;step=double(decoder.rate())/48000.;
 remaining=(decoder.samples()*48000u+decoder.rate()-1)/decoder.rate();current=source();next=source();return !decoder.failed();
}
float VitaStereoVorbis::Mono::sample(){
 if(!remaining)return 0;--remaining;const float result=current+float(phase)*(next-current);
 phase+=step;while(phase>=1.){current=next;next=source();phase-=1.;}return result;
}
bool VitaStereoVorbis::open(VitaMediaInput left,VitaMediaInput right){return m[0].open(std::move(left))&&m[1].open(std::move(right));}
size_t VitaStereoVorbis::read(int16_t*out,size_t frames){
 const auto n=size_t(std::min(uint64_t(frames),std::max(m[0].remaining,m[1].remaining)));
 for(size_t i=0;i<n;++i)for(unsigned c=0;c<2;++c)out[2*i+c]=int16_t(std::clamp(m[c].sample(),-1.f,1.f)*32767.f);
 return n;
}
