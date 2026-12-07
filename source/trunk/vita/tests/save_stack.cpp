// Reproduce menu save scanning on the Vita's 256 KiB stack.
#ifndef SAVE_IMPLEMENTATION
#define SAVE_IMPLEMENTATION "vita_save.cpp"
#endif
#include SAVE_IMPLEMENTATION
#include <pthread.h>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
static std::string fixture,folder;
static volatile unsigned touched=0;
__attribute__((noinline)) static void* menu_scan(void*){
 // Exact old ARM main frame, including its saved registers.
 volatile unsigned char caller[185968];
 for(size_t i=0;i<sizeof(caller);i+=4096)caller[i]=unsigned(i/4096);
 auto state=std::make_unique<VitaSaveState>();
 assert(read_vita_save(fixture.c_str(),*state));
 unsigned snapshots=0;for(auto&m:state->worlds)snapshots+=!m.empty();
 assert(snapshots);
 for(unsigned slot=0;slot<vita_save_slots;++slot){
  assert(write_vita_slot(folder.c_str(),slot,*state));
  assert(write_vita_slot(folder.c_str(),slot,*state));
 }
 auto entries=list_vita_saves(folder.c_str());
 for(const auto&e:entries)assert(e.exists&&e.valid);
 assert(latest_vita_slot(folder.c_str())>=0);
 assert(next_vita_auto_slot(folder.c_str())>=vita_manual_slots);
 auto loaded=std::make_unique<VitaSaveState>();
 assert(read_vita_slot(folder.c_str(),0,*loaded));
 for(const auto&e:vita_zone_exits)if(e.from==loaded->zone&&vita_exit_allowed(e,loaded->story)){
  auto next=std::make_unique<VitaSaveState>();assert(change_vita_zone(*loaded,e,*next));
  assert(write_vita_slot(folder.c_str(),1,*next));break;
 }
 for(size_t i=0;i<sizeof(caller);i+=4096)touched+=caller[i];
 printf("256 KiB thread with 185968-byte caller: nine slots, dual generations, %u world snapshots, scan/load/write/transition passed\n",snapshots);
 return nullptr;
}
int main(int argc,char**argv){
 assert(argc==3);fixture=argv[1];folder=argv[2];std::filesystem::create_directories(folder);
 pthread_attr_t attr;assert(!pthread_attr_init(&attr));assert(!pthread_attr_setstacksize(&attr,256*1024));
 pthread_t thread;assert(!pthread_create(&thread,&attr,menu_scan,nullptr));assert(!pthread_attr_destroy(&attr));assert(!pthread_join(thread,nullptr));
}
