#include "vita_pda.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 for(unsigned language:{0u,1u}){
  vita_language=language;VitaPdaSnapshot s;
  auto doc=build_vita_pda_document(s);
  assert(doc.pages.size()==7&&doc.pages[3].size()==1);
  assert(doc.pages[0][0].text==(language?"Talk to Sidorovich":"Parler \xe0 Sidorovitch"));
  s.equipment=s.door_open=s.wolf=s.scouts=s.cleared=true;s.flash=1;
  doc=build_vita_pda_document(s);assert(doc.pages[0][0].text.find(language?"Return":"Rapporter")==0);
  s.flash=2;s.zone=1;s.story=3;s.health=72;s.money=4321;s.food=670;s.weight_grams=7534;s.play_seconds=3720;
  s.bes=s.duty=true;s.enemies_alive=3;s.allies_alive=4;
  doc=build_vita_pda_document(s,{{"PM","original item description"}}, "locked information");
  assert(doc.pages[0][0].text.find(language?"Reach Agroprom":"Rejoindre Agroprom")==0);
  assert(doc.pages[3].size()==7&&doc.pages[6].size()==1);
  assert(doc.pages[5][0].text.find("4321 RU")!=std::string::npos&&doc.pages[5][0].text.find("7.5 kg")!=std::string::npos);
  assert(doc.pages[5][0].text.find("1h 2min")!=std::string::npos);
  assert(doc.pages[0][1].text==(language?"Help Bes":"Aider Bes"));
  s.bes_cleared=true;doc=build_vita_pda_document(s);
  assert(doc.pages[0][1].text==(language?"Talk to Bes":"Parler \xe0 Bes"));
  s.bes_rewarded=true;doc=build_vita_pda_document(s);assert(doc.pages[0][1].title!=(language?"Side task":"Objectif secondaire"));
  s.zone=3;s.story=6;doc=build_vita_pda_document(s);
  assert(doc.pages[0][0].text.find(language?"Find Strelok's information":"Trouver les informations")==0);
  s.story=7;doc=build_vita_pda_document(s,{},"Strelok text");
  assert(doc.pages[6][0].text=="Strelok text"&&doc.pages[0][0].text.find(language?"Recover the military":"R\xe9" "cup\xe9rer les documents")==0&&doc.pages[0][1].text.find(language?"Find Ghost":"Trouver Spectre")==0);
  // Full campaign documents stay nonempty and bounded after every saved stage.
  for(unsigned story=0;story<=9;++story)for(unsigned zone=0;zone<vita_zone_count;++zone){
   s.story=story;s.zone=zone;doc=build_vita_pda_document(s);
   for(const auto&pages:doc.pages){assert(!pages.empty()&&pages.size()<=48);
    for(const auto&page:pages)assert(!page.title.empty()&&!page.text.empty()&&page.text.size()<=500);}
  }
 }
 VitaPdaDocument doc;
 doc.add(VitaPdaTab::Encyclopedia,"",std::string(9000,'a'));
 for(const auto&p:doc.pages[6])assert(!p.title.empty()&&p.text.size()<=500);
 for(unsigned i=0;i<100;++i)doc.add(VitaPdaTab::Encyclopedia,"a","b");
 assert(doc.pages[6].size()==48);
 VitaPdaSnapshot s;doc=build_vita_pda_document(s);
 VitaPdaNavigation nav;assert(nav.tab==1);for(unsigned i=0;i<7;++i)nav.change_tab(1);assert(nav.tab==1);
 nav.change_tab(-1);assert(nav.tab==0);nav.move(-1,doc);assert(nav.rows[0]==0);
 for(unsigned i=0;i<100;++i)nav.move(1,doc);assert(nav.rows[0]==doc.pages[0].size()-1);
 for(unsigned i=0;i<20;++i)nav.map_zoom(1);assert(nav.zoom==4);
 for(unsigned i=0;i<100;++i)nav.pan(1,-1,.1f);assert(nav.center_x==.875f&&nav.center_y==.125f);
 for(unsigned i=0;i<20;++i)nav.map_zoom(-1);assert(nav.zoom==1&&nav.center_x==.5f&&nav.center_y==.5f);
 nav.pan(std::numeric_limits<float>::quiet_NaN(),0,1);assert(nav.center_x==.5f);
 const float bounds[]={-100,-100,100,100};nav.zoom=4;
 assert(nav.center_on(50,-50,bounds)&&nav.center_x==.75f&&nav.center_y==.75f);
 assert(nav.center_on(-100,100,bounds)&&nav.center_x==.125f&&nav.center_y==.125f);
 assert(!nav.center_on(std::numeric_limits<float>::infinity(),0,bounds));

 puts("PDA: seven tabs, story/contacts/unlocked articles, real statistics, pagination bounds and map navigation passed");
}
