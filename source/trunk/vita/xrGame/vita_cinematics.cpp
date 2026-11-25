#include "vita_cinematics.h"
#include "vita_cinematic_queue.h"
#include <psp2/audioout.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <atomic>
#include <memory>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
#ifdef quad
#undef quad
#endif
namespace {
VitaMediaOpen media_open=nullptr;
class YuvRenderer {
 VitaGLProgram program;GLuint buffer=0,textures[3]{};
 GLint position=-1,rect=-1;unsigned width=0,height=0,last_error=0;
public:
 ~YuvRenderer(){glDeleteTextures(3,textures);if(buffer)glDeleteBuffers(1,&buffer);program.release();}
 bool initialize(){
  const char*vs="attribute vec2 a_position; uniform vec4 u_rect; varying vec2 v_uv;"
   "void main(){vec2 xy=u_rect.xy+a_position*u_rect.zw;v_uv=a_position;gl_Position=vec4(xy.x*2.0-1.0,1.0-xy.y*2.0,0.0,1.0);}";
  const char*fs="precision mediump float; varying vec2 v_uv; uniform sampler2D u_y,u_u,u_v;"
   "void main(){float y=1.16438356*(texture2D(u_y,v_uv).r-0.0627451);"
   "float u=texture2D(u_u,v_uv).r-0.50196078;float v=texture2D(u_v,v_uv).r-0.50196078;"
   "gl_FragColor=vec4(y+1.59602678*v,y-0.39176229*u-0.81296764*v,y+2.01723214*u,1.0);}";
  if(!program.initialize(vs,fs))return false;position=program.attribute_location("a_position");rect=program.uniform_location("u_rect");
  if(position<0||rect<0)return false;
  static const float vertices[]={0,0,0,1,1,0,1,1};
  glGenBuffers(1,&buffer);if(!buffer)return false;glBindBuffer(GL_ARRAY_BUFFER,buffer);glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
  glGenTextures(3,textures);for(unsigned p=0;p<3;++p)if(!textures[p])return false;
  program.use();glUniform1i(program.uniform_location("u_y"),0);glUniform1i(program.uniform_location("u_u"),1);glUniform1i(program.uniform_location("u_v"),2);
  return glGetError()==GL_NO_ERROR;
 }
 bool upload(const VitaYuvFrame&frame){
  const bool resized=width!=frame.width||height!=frame.height;width=frame.width;height=frame.height;
  // vitaGL consumes tightly packed planes and rejects GL_UNPACK_ALIGNMENT.
  // Decoder output already has exactly width bytes per row, without padding.
  for(unsigned p=0;p<3;++p){
   const unsigned w=p?(width+1)/2:width,h=p?(height+1)/2:height;
   glActiveTexture(GL_TEXTURE0+p);glBindTexture(GL_TEXTURE_2D,textures[p]);
   if(resized){
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_LUMINANCE,w,h,0,GL_LUMINANCE,GL_UNSIGNED_BYTE,frame.planes[p].data());
   }else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_LUMINANCE,GL_UNSIGNED_BYTE,frame.planes[p].data());
  }
  glActiveTexture(GL_TEXTURE0);last_error=glGetError();return last_error==GL_NO_ERROR;
 }
 unsigned error()const{return last_error;}
 void draw(const VitaGLDevice&graphics,const VitaTheoraInfo&info){
  const float aspect=float(info.width)*info.aspect_num/(float(info.height)*info.aspect_den);
  float w=1,h=float(graphics.width())/aspect/graphics.height();if(h>1){w=1/h;h=1;}
  const float area[]={(1-w)*.5f,(1-h)*.5f,w,h};
  glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);program.use();glUniform4fv(rect,1,area);
  glBindBuffer(GL_ARRAY_BUFFER,buffer);glVertexAttribPointer(position,2,GL_FLOAT,GL_FALSE,2*sizeof(float),nullptr);glEnableVertexAttribArray(position);
  for(unsigned p=0;p<3;++p){glActiveTexture(GL_TEXTURE0+p);glBindTexture(GL_TEXTURE_2D,textures[p]);}
  glDrawArrays(GL_TRIANGLE_STRIP,0,4);glActiveTexture(GL_TEXTURE0);glEnable(GL_BLEND);
 }
};
struct Playback {
 VitaTheoraDecoder video;VitaStereoVorbis audio;VitaCinematicQueue<>queue;
 std::atomic<bool>running{false},paused{false},audio_start{false},eof{false},video_error{false},audio_error{false},audio_finished{false};
 static constexpr unsigned audio_frames=2048;
 // Audioout may retain the submitted memory until the following output/drain.
 // Keep both blocks alive in Playback until workers are joined AND the port drained.
 alignas(64)std::array<std::array<int16_t,audio_frames*2>,2>audio_buffers{};
 unsigned crop_bottom=0;
 int port=-1;unsigned volume=100,decoded=0,audio_blocks=0,audio_late_blocks=0,audio_decode_peak_us=0;
 uint64_t decode_us=0;unsigned peak_us=0;
 static int video_entry(SceSize,void*arg){
  auto*self=*static_cast<Playback**>(arg);
  while(self->running){
   if(self->paused){sceKernelDelayThread(1000);continue;}
   auto*frame=self->queue.producer_slot();if(!frame){sceKernelDelayThread(1000);continue;}
   const auto start=sceKernelGetProcessTimeWide();
   if(!self->video.next(*frame)){self->video_error=self->video.failed();self->eof=true;break;}
   const unsigned us=unsigned(sceKernelGetProcessTimeWide()-start);self->decode_us+=us;self->peak_us=std::max(self->peak_us,us);
   if(self->crop_bottom&&!frame->crop_bottom(self->crop_bottom)){self->video_error=true;break;}
   ++self->decoded;self->queue.commit();
  }return 0;
 }
 static int audio_entry(SceSize,void*arg){
  auto*self=*static_cast<Playback**>(arg);
  self->port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,audio_frames,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(self->port<0){self->audio_error=true;return 0;}
  const int gain=int(std::min(100u,self->volume)*32768u/100u);int volumes[]={gain,gain};
  sceAudioOutSetVolume(self->port,static_cast<SceAudioOutChannelFlag>(SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH),volumes);
  unsigned buffer_index=0;bool audio_eof=false;
  while(self->running){
   if(self->paused||!self->audio_start||audio_eof){sceKernelDelayThread(1000);continue;}
   auto*pcm=self->audio_buffers[buffer_index].data();
   const auto decode_start=sceKernelGetProcessTimeWide();
   const auto n=self->audio.read(pcm,audio_frames);
   const auto elapsed=unsigned(sceKernelGetProcessTimeWide()-decode_start);
   self->audio_decode_peak_us=std::max(self->audio_decode_peak_us,elapsed);
   if(elapsed>uint64_t(audio_frames)*1000000u/48000u)++self->audio_late_blocks;
   if(self->audio.failed()){self->audio_error=true;break;}
   if(n<audio_frames)std::fill(pcm+n*2,pcm+audio_frames*2,0);
   if(sceAudioOutOutput(self->port,pcm)<0){self->audio_error=true;break;}
   ++self->audio_blocks;buffer_index^=1;
   if(n<audio_frames){audio_eof=true;self->audio_finished=true;}
  }return 0;
 }
};
SceUID start_worker(const char*name,int(*entry)(SceSize,void*),Playback*self,int priority){
 const auto thread=sceKernelCreateThread(name,entry,priority,0x20000,0,0,nullptr);
 if(thread<0)return thread;
 if(sceKernelStartThread(thread,sizeof(self),&self)<0){sceKernelDeleteThread(thread);return -1;}return thread;
}
bool join_worker(SceUID thread){
 if(thread<0)return true;SceUInt timeout=2000000;
 if(sceKernelWaitThreadEnd(thread,nullptr,&timeout)<0)return false;sceKernelDeleteThread(thread);return true;
}
}
void set_vita_cinematic_source(VitaMediaOpen open){media_open=open;}
VitaMovieResult play_vita_movie(VitaGLDevice&graphics,unsigned movie,unsigned volume,VitaCinematicLog log){
 if(movie>=vita_cinematics.size()||!media_open){if(log)log("debug_cinematic source_unavailable=1\n");return VitaMovieResult::Missing;}
 const auto*name=vita_cinematics[movie].file;
 const std::string video_path=std::string("textures\\intro\\")+name+".ogm";
 const char*audio_name=movie==12?"thq_logo_audio":name;
 const std::string audio_base=std::string("sounds\\characters_voice\\scenario\\video\\")+audio_name;
 auto video_input=media_open(video_path.c_str()),left=media_open((audio_base+"_l.ogg").c_str()),right=media_open((audio_base+"_r.ogg").c_str());
 if(!video_input||!left||!right){if(log)log("debug_cinematic original_asset_missing=1\n");return VitaMovieResult::Missing;}
 std::unique_ptr<Playback>state(new Playback);auto&s=*state;s.volume=volume;
 if(!s.video.open(std::move(video_input))||!s.audio.open(std::move(left),std::move(right))){
  char trace[180];snprintf(trace,sizeof(trace),"debug_cinematic original_headers_failed=%s video=%s\n",name,s.video.error());if(log)log(trace);return VitaMovieResult::Failed;
 }
 auto info=s.video.info();s.queue.allocate(info.width,info.height);
 // Retail GSC OGM contains eight near-zero Y/Cb/Cr rows, which convert to green.
 // They are encoded padding, also visible in an independent FFmpeg decode.
 if(movie==11&&info.width==800&&info.height==360){s.crop_bottom=8;info.height-=8;
  if(log)log("debug_cinematic crop_bottom=8 asset=intro_gsc\n");}
 YuvRenderer renderer;VitaUiCanvas canvas;
 if(!renderer.initialize()||!canvas.initialize()){canvas.release();if(log)log("debug_cinematic yuv_shader_failed=1\n");return VitaMovieResult::Failed;}
 const GLuint hint=prepare_vita_movie_hint();VitaMovieResult result=VitaMovieResult::Failed;
 s.running=true;const auto video_thread=start_worker("stalker_theora",Playback::video_entry,&s,0x10000110);
 const auto audio_thread=start_worker("stalker_vorbis",Playback::audio_entry,&s,0x10000100);
 bool render_failed=false;unsigned shown=0,dropped=0;uint64_t play_start=0,pause_start=0,paused_us=0,last_pts=0;
 const uint64_t frame_us=uint64_t(1000000)*info.fps_den/info.fps_num;
 if(video_thread>=0&&audio_thread>=0){
  char trace[170];snprintf(trace,sizeof(trace),"debug_cinematic begin=%s codec=theora original=1 width=%u height=%u fps=%u/%u\n",
   name,info.width,info.height,info.fps_num,info.fps_den);if(log)log(trace);
  VitaMovieClock clock;clock.begin(sceKernelGetProcessTimeWide());VitaCinematicButtons buttons;vglWaitVblankStart(GL_TRUE);
  for(;;){
   const auto now=sceKernelGetProcessTimeWide();SceCtrlData pad{};sceCtrlPeekBufferPositive(0,&pad,1);
   const unsigned pressed=buttons.update(pad.buttons,SCE_CTRL_CROSS|SCE_CTRL_CIRCLE);
   if(pressed&SCE_CTRL_CIRCLE){result=VitaMovieResult::Skipped;break;}
   if(pressed&SCE_CTRL_CROSS){
    const bool pause=!clock.paused;
    if(pause)pause_start=now;else if(play_start)paused_us+=now-pause_start;
    clock.pause(pause,now);s.paused=pause;
   }
   if(s.video_error||s.audio_error||clock.timed_out(now)){
    if(log)log(s.audio_error?"debug_cinematic vorbis_failed=1\n":s.video_error?"debug_cinematic theora_failed=1\n":"debug_cinematic progress_timeout=1\n");break;
   }
   const uint64_t target=play_start?now-play_start-paused_us:0;
   if(!clock.paused){
    const auto*frame=s.queue.front();
    while(frame&&(!shown||frame->time_us<=target)){
     const auto*next=s.queue.next();
     if(shown&&next&&next->time_us<=target){s.queue.pop();++dropped;frame=s.queue.front();continue;}
     if(!renderer.upload(*frame)){
      char trace[160];snprintf(trace,sizeof(trace),"debug_cinematic yuv_upload_failed=1 gl_error=0x%04x width=%u height=%u\n",renderer.error(),frame->width,frame->height);
      if(log)log(trace);render_failed=true;break;
     }
     last_pts=frame->time_us;clock.frame(now,last_pts);++shown;s.queue.pop();
     if(!play_start){play_start=now;paused_us=0;s.audio_start=true;}
     break;
    }
   }
   if(render_failed)break;
   if(s.eof&&s.audio_finished&&!s.queue.front()&&shown&&!clock.paused&&target>=last_pts+frame_us){result=VitaMovieResult::Finished;break;}
   graphics.begin_frame(0,0,0);
   if(shown)renderer.draw(graphics,info);
   if(hint&&(!shown||last_pts<3500000||clock.paused)){
    const float uv[]={0,0,1,1},white[]={1,1,1,1};glEnable(GL_BLEND);canvas.begin();canvas.quad(hint,{.2f,.925f,.6f,.045f},uv,white,1);canvas.end();
   }
   graphics.present();
  }
 }
 glFinish();s.running=false;
 const bool video_joined=join_worker(video_thread),audio_joined=join_worker(audio_thread);
 if(video_joined&&audio_joined){
  if(s.port>=0){sceAudioOutOutput(s.port,nullptr);sceAudioOutReleasePort(s.port);}
  char trace[210];snprintf(trace,sizeof(trace),"debug_cinematic end=%s result=%u decoded=%u shown=%u dropped=%u decode_mean_us=%u decode_peak_us=%u\n",
   name,unsigned(result),s.decoded,shown,dropped,s.decoded?unsigned(s.decode_us/s.decoded):0,s.peak_us);if(log)log(trace);
  snprintf(trace,sizeof(trace),"debug_cinematic audio_blocks=%u block_frames=%u decode_peak_us=%u late_blocks=%u\n",
   s.audio_blocks,Playback::audio_frames,s.audio_decode_peak_us,s.audio_late_blocks);if(log)log(trace);
 }else{
  result=VitaMovieResult::Failed;if(log)log("debug_cinematic worker_join_timeout retained=1\n");state.release();
 }
 if(hint)glDeleteTextures(1,&hint);canvas.release();glEnable(GL_DEPTH_TEST);glEnable(GL_BLEND);vglWaitVblankStart(GL_FALSE);
 return result;
}
void browse_vita_cinematics(VitaGLDevice&graphics,const VitaGLTexture&background,unsigned volume,VitaCinematicLog log){
 VitaCinemaMenu ui;if(!ui.initialize())return;
 unsigned choice=0;bool error=false;VitaCinematicButtons buttons;
 vglWaitVblankStart(GL_TRUE);
 for(;;){
  SceCtrlData pad{};sceCtrlPeekBufferPositive(0,&pad,1);
  const unsigned pressed=buttons.update(pad.buttons,SCE_CTRL_CROSS|SCE_CTRL_CIRCLE|SCE_CTRL_TRIANGLE);
  if(pressed&SCE_CTRL_CIRCLE)break;
  if(pressed&(SCE_CTRL_UP|SCE_CTRL_DOWN)){choice=(choice+((pressed&SCE_CTRL_UP)?vita_cinematics.size()-1:1))%vita_cinematics.size();error=false;}
  if(pressed&SCE_CTRL_CROSS){const auto result=play_vita_movie(graphics,choice,volume,log);error=result==VitaMovieResult::Failed||result==VitaMovieResult::Missing;
   buttons={};vglWaitVblankStart(GL_TRUE);}
  ui.draw(graphics,background,choice,error);
 }
}
