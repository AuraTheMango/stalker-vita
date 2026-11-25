// Production direct-OGM player, real codecs; only Vita scheduling, audio and GL are simulated.
#include "vita_cinematic_state.h"
#include "vita_ogg_decoder.h"
#include <cassert>
#include <cstdio>
#include <array>
#include <atomic>
#include <map>
#include <set>
#include <thread>
#include <chrono>
#include <string>
#include <cstring>
using GLuint=unsigned;using GLint=int;using SceUID=int;using SceSize=unsigned;using SceUInt=unsigned;
constexpr int GL_TEXTURE_2D=1,GL_LUMINANCE=2,GL_UNSIGNED_BYTE=3,GL_TRUE=1,GL_FALSE=0,
 GL_UNPACK_ALIGNMENT=4,GL_TEXTURE0=8,GL_TEXTURE_MIN_FILTER=11,GL_TEXTURE_MAG_FILTER=12,
 GL_LINEAR=13,GL_TEXTURE_WRAP_S=14,GL_TEXTURE_WRAP_T=15,GL_CLAMP_TO_EDGE=16,GL_ARRAY_BUFFER=17,
 GL_STATIC_DRAW=18,GL_NO_ERROR=0,GL_DEPTH_TEST=19,GL_BLEND=20,GL_FLOAT=21,GL_TRIANGLE_STRIP=22;
constexpr int SCE_AUDIO_OUT_PORT_TYPE_MAIN=0,SCE_AUDIO_OUT_MODE_STEREO=2;
constexpr int SCE_CTRL_CIRCLE=1,SCE_CTRL_CROSS=2,SCE_CTRL_TRIANGLE=4,SCE_CTRL_UP=8,SCE_CTRL_DOWN=16;
enum SceAudioOutChannelFlag {SCE_AUDIO_VOLUME_FLAG_L_CH=1,SCE_AUDIO_VOLUME_FLAG_R_CH=2};
struct SceCtrlData{unsigned buttons=0;};
enum class Mode{Normal,Missing,BadHeader,ShaderFailure,ThreadFailure,AudioFailure,UploadFailure,Skip,Pause};
Mode mode;unsigned presents=0,next_texture=0,uploads=0,source_open=0,source_close=0;
const int16_t*pending_audio=nullptr;std::vector<int16_t>pending_copy,played_pcm;unsigned output_frames=0;
std::atomic<unsigned> audio_output{0};std::atomic<int>ports{0};std::atomic<uint64_t>time_us{1};
std::set<unsigned>textures;unsigned buffers=0,programs=0;bool vblank=false;unsigned gl_error=0;
std::string root;unsigned paused_checks=0;std::vector<std::string>logs;
uint64_t sceKernelGetProcessTimeWide(){return time_us.load();}
void sceKernelDelayThread(unsigned us){std::this_thread::sleep_for(std::chrono::microseconds(us));}
void glGenTextures(unsigned n,GLuint*p){while(n--){*p=++next_texture;textures.insert(*p++);}}
void glBindTexture(int,GLuint t){assert(!t||textures.count(t));}
void glDeleteTextures(unsigned n,const GLuint*p){while(n--){if(*p)assert(textures.erase(*p)==1);++p;}}
void glGenBuffers(unsigned n,GLuint*p){while(n--){*p++=++buffers;}}
void glDeleteBuffers(unsigned n,const GLuint*){assert(buffers>=n);buffers-=n;}
void glBindBuffer(int,GLuint){}void glBufferData(int,size_t,const void*,int){}
void glUniform1i(int,int){}void glUniform4fv(int,unsigned,const float*){}
// Match the linked vitaGL: only UNPACK_ROW_LENGTH is accepted (no alignment enum).
void glPixelStorei(int,int){gl_error=0x0500;}void glActiveTexture(int){}void glTexParameteri(int,int,int){}
void glTexImage2D(int,int,int,unsigned w,unsigned h,int,int,int,const void*p){assert(p&&((w==800&&h==352)||(w==400&&h==176)));++uploads;if(mode==Mode::UploadFailure)gl_error=0x0502;}
void glTexSubImage2D(int,int,int,int,unsigned w,unsigned h,int,int,const void*p){assert(p&&((w==800&&h==352)||(w==400&&h==176)));++uploads;if(mode==Mode::UploadFailure)gl_error=0x0502;}
int glGetError(){auto error=gl_error;gl_error=0;return error;}void glDisable(int){}void glEnable(int){}
void glVertexAttribPointer(int,int,int,int,int,const void*){}void glEnableVertexAttribArray(int){}
void glDrawArrays(int,int,int){}void glFinish(){}void vglWaitVblankStart(int b){vblank=b;}
int sceAudioOutOpenPort(int,int frames,int rate,int){assert((frames==512||frames==2048)&&rate==48000);output_frames=frames;if(mode==Mode::AudioFailure)return -1;++ports;return 9;}
int sceAudioOutSetVolume(int,SceAudioOutChannelFlag,int*v){assert(v[0]==16384&&v[1]==16384);return 0;}
int sceAudioOutOutput(int,const void*p){
 // Model the queued buffer retained after return, until the next output/drain.
 if(pending_audio){
  assert(p!=pending_audio);
  assert(std::equal(pending_copy.begin(),pending_copy.end(),pending_audio));
  played_pcm.insert(played_pcm.end(),pending_copy.begin(),pending_copy.end());
 }
 pending_audio=static_cast<const int16_t*>(p);
 if(p){pending_copy.assign(pending_audio,pending_audio+output_frames*2);++audio_output;
  std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 return 0;
}
int sceAudioOutReleasePort(int){--ports;return 0;}
struct Worker{int(*entry)(SceSize,void*)=nullptr;std::thread thread;};
std::map<int,Worker>workers;int next_worker=0;
int sceKernelCreateThread(const char*,int(*fn)(SceSize,void*),int,int,int,int,void*){
 if(mode==Mode::ThreadFailure)return -1;auto id=++next_worker;workers[id].entry=fn;return id;
}
int sceKernelStartThread(int id,SceSize size,void*p){assert(size==sizeof(void*));auto copy=*static_cast<void**>(p);auto fn=workers.at(id).entry;
 workers.at(id).thread=std::thread([copy,fn](){void*arg=copy;fn(sizeof(arg),&arg);});return 0;}
int sceKernelWaitThreadEnd(int id,void*,SceUInt*){workers.at(id).thread.join();return 0;}
int sceKernelDeleteThread(int id){assert(!workers.at(id).thread.joinable());workers.erase(id);return 0;}
int sceCtrlPeekBufferPositive(int,SceCtrlData*p,int){
 p->buttons=mode==Mode::Skip&&presents==4?SCE_CTRL_CIRCLE:
 mode==Mode::Pause&&(presents==4||presents==8)?SCE_CTRL_CROSS:0;return 1;
}
struct VitaGLDevice{
 int width()const{return 960;}int height()const{return 544;}void begin_frame(float,float,float){}
 void present(){assert(++presents<2000);time_us+=33333;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
};
struct VitaGLTexture{};
struct VitaGLProgram{
 bool live=false;bool initialize(const char*,const char*){if(mode==Mode::ShaderFailure)return false;live=true;++programs;return true;}
 int attribute_location(const char*){return 0;}int uniform_location(const char*){return 0;}
 void use(){}void release(){if(live){--programs;live=false;}}
};
struct VitaUiCanvas{bool initialize(){return true;}void release(){}void begin(){}void end(){}
 void quad(GLuint,const std::array<float,4>&,const float*,const float*,float){}
};
struct VitaCinemaMenu{bool initialize(){return true;}void draw(VitaGLDevice&,const VitaGLTexture&,unsigned,bool){}};
GLuint prepare_vita_movie_hint(){GLuint t;glGenTextures(1,&t);return t;}
using VitaCinematicLog=void(*)(const char*);
struct File{FILE*f;};
size_t input_read(void*h,void*p,size_t n){assert(n<=32768);return fread(p,1,n,static_cast<File*>(h)->f);}
bool input_seek(void*h,uint64_t off){return fseek(static_cast<File*>(h)->f,long(off),SEEK_SET)==0;}
void input_close(void*h){auto*f=static_cast<File*>(h);fclose(f->f);delete f;++source_close;}
VitaMediaInput open_input(const char*name){
 if(mode==Mode::Missing)return {};
 std::string path=root+"/"+name;for(auto&c:path)if(c=='\\')c='/';
 FILE*f=nullptr;if(mode==Mode::BadHeader){f=tmpfile();assert(f);fputs("invalid Ogg headers",f);}
 else f=fopen(path.c_str(),"rb");assert(f);fseek(f,0,SEEK_END);const long bytes=ftell(f);rewind(f);
 ++source_open;return {new File{f},{input_read,input_seek,input_close},uint64_t(bytes)};
}
#include "cinematic_player.inc"
void trace(const char*s){logs.emplace_back(s);}
int main(int argc,char**argv){
 assert(argc==2);root=argv[1];VitaGLDevice graphics;
 mode=Mode::Normal;
 std::vector<int16_t>reference;
 {
  VitaStereoVorbis audio;
  assert(audio.open(open_input("sounds/characters_voice/scenario/video/intro_gsc_l.ogg"),open_input("sounds/characters_voice/scenario/video/intro_gsc_r.ogg")));
  std::array<int16_t,4096>block{};
  for(;;){auto count=audio.read(block.data(),2048);assert(!audio.failed());
   std::fill(block.begin()+count*2,block.end(),0);reference.insert(reference.end(),block.begin(),block.end());if(count<2048)break;}
 }
 set_vita_cinematic_source(open_input);
 for(auto m:{Mode::Normal,Mode::Missing,Mode::BadHeader,Mode::ShaderFailure,Mode::ThreadFailure,Mode::AudioFailure,Mode::UploadFailure,Mode::Skip,Mode::Pause,Mode::Normal}){
  mode=m;presents=uploads=0;time_us=1;audio_output=0;logs.clear();played_pcm.clear();
  auto result=play_vita_movie(graphics,11,50,trace);
  const auto expected=m==Mode::Missing?VitaMovieResult::Missing:m==Mode::Skip?VitaMovieResult::Skipped:
    (m==Mode::Normal||m==Mode::Pause)?VitaMovieResult::Finished:VitaMovieResult::Failed;
  if(m==Mode::UploadFailure){
   bool precise=false,misleading=false;
   for(const auto&log:logs){precise|=log.find("yuv_upload_failed=1")!=std::string::npos;misleading|=log.find("theora_failed=1")!=std::string::npos;}
   assert(precise&&!misleading);
  }
  assert(result==expected);
  assert(!gl_error&&source_open==source_close&&textures.empty()&&workers.empty()&&!ports&&buffers==0&&programs==0&&!vblank);
  if(result==VitaMovieResult::Finished){assert(uploads&&audio_output);assert(played_pcm==reference);if(m==Mode::Pause)assert(presents>8);}
  printf("mode=%u result=%u uploads=%u presents=%u cleanup=ok\n",unsigned(m),unsigned(result),uploads,presents);
 }
 puts("direct OGM player: real codecs, EOF/replay, missing/corrupt assets, shader/thread/audio failure, skip/pause, retained-buffer immutability, exact PCM stream and cleanup passed");
}
