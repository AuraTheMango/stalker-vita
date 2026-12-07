#pragma once
#include "vita_locale.h"
#include "vita_campaign.h"
#include "vita_pda_history.h"
#include <array>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

enum class VitaPdaTab:unsigned {Missions,Map,Journal,Contacts,Ranking,Statistics,Encyclopedia,Count};
constexpr size_t vita_pda_tab_count=size_t(VitaPdaTab::Count);
inline const char* vita_pda_tab_label(unsigned tab){
 const char*fr[]={"Missions","Carte","Journal","Contacts","Class.","Statistiques","Encycl."};
 const char*en[]={"Tasks","Map","Diary","Contacts","Ranking","Statistics","Encycl."};
 return tab<vita_pda_tab_count?(vita_language?en[tab]:fr[tab]):"";
}
struct VitaPdaPage{std::string title,text;};
struct VitaPdaDocument{
 std::array<std::vector<VitaPdaPage>,vita_pda_tab_count> pages;
 void add(VitaPdaTab tab,std::string title,std::string text){
  auto&out=pages[size_t(tab)];
  if(title.empty())title=vita_pda_tab_label(unsigned(tab));
  if(text.empty())text=vita_text("Aucune information.","No information.");
  if(text.size()>4096)text.resize(4096);
  do{
   if(out.size()>=48)return;
   size_t end=std::min(size_t(500),text.size());
   unsigned lines=0;
   for(size_t i=0;i<end;++i)if(text[i]=='\n'&&++lines==10){end=i;break;}
   if(end<text.size()&&text[end]!='\n'){auto split=text.rfind(' ',end);if(split!=std::string::npos&&split>200)end=split;}
   out.push_back({title,text.substr(0,end)});text.erase(0,end);
   while(!text.empty()&&(text.front()==' '||text.front()=='\n'||text.front()=='\r'))text.erase(0,1);
  }while(!text.empty());
 }
};
struct VitaPdaRank{std::string name;unsigned score=0;};
inline bool vita_read_character_rank(const std::string&xml,const char*id,unsigned&rank){
 const auto a=xml.find(std::string("id=\"")+id+"\"");
 const auto end=xml.find("</specific_character>",a),tag=xml.find("<rank>",a),last=xml.find("</rank>",tag);
 if(a==std::string::npos||end==std::string::npos||tag==std::string::npos||last==std::string::npos||last>end||last-tag>16)return false;
 unsigned n=0;bool digit=false;
 for(size_t i=tag+6;i<last;++i){const char c=xml[i];if(c==' '||c=='\t'||c=='\r'||c=='\n')continue;
  if(c<'0'||c>'9')return false;n=n*10+unsigned(c-'0');digit=true;if(n>10000000)return false;}
 if(!digit)return false;rank=n;return true;
}
struct VitaPdaSnapshot{
 unsigned zone=0,story=0,flash=0,health=100,money=0,food=0,weight_grams=0,play_seconds=0;
 bool equipment=false,door_open=false,wolf=false,scouts=false,cleared=false,bes=false,duty=false,bes_cleared=false,bes_rewarded=false;
 unsigned allies_alive=0,enemies_alive=0;
 VitaPdaHistory history;
 std::vector<VitaPdaRank>ranks;
};
inline VitaPdaDocument build_vita_pda_document(const VitaPdaSnapshot&s,
 const std::vector<VitaPdaPage>&articles={},const std::string&strelok=""){
 VitaPdaDocument doc;
 auto say=[](const char*fr,const char*en){return std::string(vita_text(fr,en));};
 const char*goals_fr[]={"Parler \xe0 Sidorovitch","Sortir du bunker","Parler au Loup","Rencontrer les hommes du Loup",
  "Aider Allegro","Parler \xe0 Allegro","Rapporter la cl\xe9 USB \xe0 Sidorovitch","Rejoindre la D\xe9" "charge",
  "D\xe9" "fendre le hangar","Parler \xe0 Seriy","Rejoindre Agroprom","Aider la Taupe","Parler \xe0 la Taupe",
  "Trouver la planque de Strelok","Trouver les informations de Strelok","Trouver Spectre"};
 const char*goals_en[]={"Talk to Sidorovich","Leave the bunker","Talk to Wolf","Meet Wolf's men","Help Nimble",
  "Talk to Nimble","Return the flash drive to Sidorovich","Reach the Garbage","Defend the hangar","Talk to Seriy",
  "Reach Agroprom","Help Mole","Talk to Mole","Find Strelok's stash","Find Strelok's information","Find Ghost"};
 unsigned current=!s.equipment?0:!s.door_open&&s.story==0?1:!s.wolf&&s.story==0?2:
  !s.scouts&&s.story==0?3:!s.cleared&&s.story==0?4:s.flash==0&&s.story==0?5:s.flash==1?6:
  s.story<=1?(s.zone==0?7:8):s.story==2?9:s.story==3?(s.zone<2?10:11):
  s.story==4?12:s.story==5?13:s.story==6?14:15;
 auto goal=[&](unsigned i){return std::string(vita_language?goals_en[i]:goals_fr[i]);};
 doc.add(VitaPdaTab::Missions,say("Objectif actuel","Current task"),s.story>=9?
 say("Trouver la seconde cl\xe9 de X18 dans la Vall\xe9" "e obscure","Find the second key to X18 in the Dark Valley"):
 s.story>=8?say("Apporter les documents militaires au Barman, au Bar","Bring the military documents to the Barkeep in the Bar"):
 s.story>=7?say("R\xe9" "cup\xe9rer les documents militaires \xe0 Agroprom","Recover the military documents in Agroprom"):goal(current));
 if(s.story>=7)doc.add(VitaPdaTab::Missions,say("Recherche de Strelok","Strelok investigation"),s.story>=9?
 say("Spectre travaillait pour les scientifiques. Piste : le lac Yantar.","Ghost worked for the scientists. Lead: Lake Yantar."):goal(15));
 if(s.bes&&!s.bes_rewarded)doc.add(VitaPdaTab::Missions,say("Objectif secondaire","Side task"),
  s.bes_cleared?say("Parler \xe0 Bes","Talk to Bes"):say("Aider Bes","Help Bes"));
 // State-derived history survives loading without inventing timestamps or completion counters.
 for(unsigned i=0;i<current;++i){
  // Travel to Agroprom and its battle are not complete merely because Seriy has spoken.
  if(i==10&&s.zone<2&&s.story<4)continue;
  doc.add(VitaPdaTab::Missions,say("Termin\xe9","Completed"),goal(i));
  doc.add(VitaPdaTab::Journal,say("Progression enregistr\xe9" "e","Recorded progress"),goal(i));
 }
 auto contact=[&](const char*fr,const char*en,const char*rolefr,const char*roleen){
  doc.add(VitaPdaTab::Contacts,say(fr,en),say(rolefr,roleen));
 };
 contact("Sidorovitch","Sidorovich","Marchand du Cordon. Bunker du village des d\xe9" "butants.","Cordon trader. Bunker in the rookie village.");
 if(s.wolf||s.story)contact("Le Loup","Wolf","Stalker du village des d\xe9" "butants, au Cordon.","Stalker in the rookie village, Cordon.");
 if(s.scouts||s.story)contact("Les hommes du Loup","Wolf's men","Groupe rencontr\xe9 pr\xe8s du camp des bandits du Cordon.","Group met near the Cordon bandit camp.");
 if(s.flash||s.story)contact("Allegro","Nimble","Stalker secouru au Cordon.","Stalker rescued in the Cordon.");
 if(s.bes)contact("Bes","Bes","Stalker rencontr\xe9 \xe0 la D\xe9" "charge.","Stalker met in the Garbage.");
 if(s.story>=3)contact("Seriy","Seriy","Stalker du hangar de la D\xe9" "charge.","Stalker at the Garbage hangar.");
 if(s.story>=5)contact("La Taupe","Mole","Stalker rencontr\xe9 \xe0 Agroprom.","Stalker met at Agroprom.");
 if(s.duty)contact("Prapor","Prapor","Membre du Devoir rencontr\xe9 au barrage.","Duty member met at the checkpoint.");

 if(s.story>=9)contact("Le Barman","Barkeep","Marchand du bar des 100 Rads.","Trader at the 100 Rads bar.");
 const unsigned score=s.history.score();
 const char*rank=score>=900?vita_text("Ma\xee" "tre","Master"):score>=600?vita_text("V\xe9t\xe9ran","Veteran"):
  score>=300?vita_text("Exp\xe9riment\xe9","Experienced"):vita_text("D\xe9" "butant","Rookie");
 doc.add(VitaPdaTab::Ranking,say("Le Marqu\xe9","Marked One"),say("Rang : ","Rank: ")+rank+"\n"+
  say("Score : ","Score: ")+std::to_string(score)+"\n"+
  say("Points enregistr\xe9s depuis cette version. Rangs : 300 / 600 / 900.",
      "Points recorded since this version. Ranks: 300 / 600 / 900."));
 auto ranking=s.ranks;ranking.push_back({say("Le Marqu\xe9","Marked One"),score});
 std::stable_sort(ranking.begin(),ranking.end(),[](const auto&a,const auto&b){return a.score>b.score;});
 std::string table;
 for(unsigned i=0;i<ranking.size();++i)table+=std::to_string(i+1)+". "+ranking[i].name+" : "+std::to_string(ranking[i].score)+"\n";
 doc.add(VitaPdaTab::Ranking,say("Contacts connus","Known contacts"),table+
  say("\nRangs des contacts lus dans leurs fiches originales. Simulation globale d'A-Life indisponible.",
      "\nContact ranks read from their original profiles. Global A-Life simulation unavailable."));
 for(unsigned i=0;i<s.history.count;++i){
  const auto&e=s.history.events[i];std::string text;
  if(e.id>=1&&e.id<=10){
   const char*fr[]={"D\xe9" "but de l'aventure","Rejoindre la D\xe9" "charge","Hangar d\xe9" "fendu","Conversation avec Seriy",
    "Assaut d'Agroprom termin\xe9","Conversation avec la Taupe","Planque de Strelok d\xe9" "couverte",
    "Informations de Strelok r\xe9" "cup\xe9r\xe9" "es","Documents militaires r\xe9" "cup\xe9r\xe9" "s","Documents remis au Barman"};
   const char*en[]={"Adventure started","Reach the Garbage","Hangar defended","Conversation with Seriy",
    "Agroprom assault completed","Conversation with Mole","Strelok's stash discovered","Strelok's information recovered",
    "Military documents recovered","Documents delivered to the Barkeep"};
   text=vita_language?en[e.id-1]:fr[e.id-1];
  }else if(e.id>=32&&e.id<32+vita_zone_count)
   text=say("Zone visit\xe9" "e : ","Area visited: ")+(vita_language?vita_campaign_zones[e.id-32].english:vita_campaign_zones[e.id-32].french);
  else if(e.id>=96&&e.id<96+vita_zone_count)text=say("Combat d\xe9" "clench\xe9 : ","Combat started: ")+(vita_language?vita_campaign_zones[e.id-96].english:vita_campaign_zones[e.id-96].french);
  else if(e.id>=112&&e.id<112+vita_zone_count)text=say("Groupe hostile neutralis\xe9 : ","Hostile group defeated: ")+(vita_language?vita_campaign_zones[e.id-112].english:vita_campaign_zones[e.id-112].french);
  else if(e.id==64)text=say("Sangsue abattu","Bloodsucker killed");
  else if(e.id==65)text=say("Contr\xf4leur abattu","Controller killed");
  if(!text.empty())doc.add(VitaPdaTab::Journal,
   std::to_string(e.seconds/3600)+"h "+std::to_string(e.seconds/60%60)+"m "+std::to_string(e.seconds%60)+"s",text);
 }

 const auto zone=std::min(s.zone,unsigned(vita_zone_count-1));

 doc.add(VitaPdaTab::Map,vita_language?vita_campaign_zones[zone].english:vita_campaign_zones[zone].french,
  say("Aucune carte disponible pour cette zone.","No map available for this area."));
 doc.add(VitaPdaTab::Statistics,say("Statistiques du Marqu\xe9","Marked One statistics"),
  say("Zone : ","Area: ")+(vita_language?vita_campaign_zones[zone].english:vita_campaign_zones[zone].french)+"\n"+
  say("Temps de jeu : ","Playing time: ")+std::to_string(s.play_seconds/3600)+"h "+std::to_string(s.play_seconds/60%60)+"min\n"+
  say("Sant\xe9 : ","Health: ")+std::to_string(s.health)+"%\n"+say("Nourriture : ","Food: ")+std::to_string(s.food/10)+"%\n"+
  say("Argent : ","Money: ")+std::to_string(s.money)+" RU\n"+say("Poids : ","Weight: ")+
  std::to_string(s.weight_grams/1000)+"."+std::to_string(s.weight_grams/100%10)+" kg\n"+
  say("Alli\xe9s vivants dans la zone : ","Living allies in this area: ")+std::to_string(s.allies_alive)+"\n"+
  say("Ennemis vivants dans la zone : ","Living enemies in this area: ")+std::to_string(s.enemies_alive)+"\n"+
  say("Ennemis abattus : ","Enemies killed: ")+std::to_string(s.history.hostile_kills)+"\n"+
  say("Mutants abattus : ","Mutants killed: ")+std::to_string(s.history.mutant_kills)+"\n"+
  say("Alli\xe9s abattus : ","Allies killed: ")+std::to_string(s.history.friendly_kills)+"\n"+
  say("Tirs : ","Shots: ")+std::to_string(s.history.shots)+"\n"+
  say("Attaques ayant touch\xe9 : ","Attacks that hit: ")+std::to_string(s.history.hits));
 for(const auto&article:articles)doc.add(VitaPdaTab::Encyclopedia,article.title,article.text);
 if(s.story>=7&&!strelok.empty()){
  doc.add(VitaPdaTab::Encyclopedia,say("Informations de Strelok","Strelok's information"),strelok);
  doc.add(VitaPdaTab::Journal,say("Planque de Strelok","Strelok's stash"),say("Les informations de la cl\xe9 USB ont \xe9t\xe9 r\xe9" "cup\xe9r\xe9" "es.","The flash drive information has been recovered."));
 }
 for(size_t i=0;i<doc.pages.size();++i)if(doc.pages[i].empty())
  doc.add(VitaPdaTab(i),vita_pda_tab_label(i),say("Aucune information enregistr\xe9" "e.","No information recorded."));
 return doc;
}
struct VitaPdaNavigation{
 unsigned tab=unsigned(VitaPdaTab::Map);
 std::array<size_t,vita_pda_tab_count> rows{};
 float zoom=1,center_x=.5f,center_y=.5f;
 void change_tab(int direction){tab=(tab+vita_pda_tab_count+(direction<0?-1:1))%vita_pda_tab_count;}
 void move(int direction,const VitaPdaDocument&doc){
  auto&row=rows[tab];const auto count=doc.pages[tab].size();
  if(direction<0){if(row)--row;}else if(row+1<count)++row;
 }
 void clamp_map(){const float half=.5f/zoom;center_x=std::clamp(center_x,half,1-half);center_y=std::clamp(center_y,half,1-half);}

 bool center_on(float x,float z,const float bounds[4]){
  const float w=bounds[2]-bounds[0],h=bounds[3]-bounds[1];
  if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(w)||!std::isfinite(h)||!(w>0&&h>0))return false;
  center_x=(x-bounds[0])/w;center_y=(bounds[3]-z)/h;clamp_map();return true;
 }
 void map_zoom(int direction){zoom=std::clamp(zoom*(direction<0?.8f:1.25f),1.f,4.f);clamp_map();}
 void pan(float x,float y,float dt){
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(dt))return;
  dt=std::clamp(dt,0.f,.1f);center_x+=x*dt*.65f/zoom;center_y+=y*dt*.65f/zoom;clamp_map();
 }
};
