#include "vita_campaign_dialogue.h"
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==2);
 for(const char*lang:{"fra","eng"}){
  std::ifstream f(std::string(argv[1])+"/config/text/"+lang+"/stable_dialogs_garbage.xml",std::ios::binary);assert(f);
  const std::string xml((std::istreambuf_iterator<char>(f)),{});
  unsigned initial=0;
  for(unsigned kind=0;kind<4;++kind){const auto pages=read_vita_population_pages(xml,kind);assert(!pages.empty());
   for(const auto&p:pages)assert(!p.empty()&&p.size()<=600);
   if(kind<2)initial+=pages.size();else assert(pages.size()<=8);
   std::cout<<lang<<" kind="<<kind<<" pages="<<pages.size()<<"\n";
  }assert(initial<=8);
 }
}
