// Compile against the actual input branches extracted from main.cpp.
#include <algorithm>
#include <cassert>
#include <string>
#include <vector>
#include "vita_garbage_population.h"
#include "vita_pda_history.h"
VitaPdaHistory pda_history;unsigned played_seconds=123;
constexpr unsigned SCE_CTRL_CIRCLE=1,SCE_CTRL_CROSS=2;
void* g_boot_log=nullptr;
void write_boot_log(void*,const char*){}
struct Movement{void cancel_input(){}}movement;
struct UI{int campaign_population=-1;bool ready=true,campaign_road=false,campaign_information=false;bool set_campaign_page(const char*,const std::string&){return ready;}}trader_ui;
VitaInventory inventory;
const char*campaign_name(){return "Sidorovitch";}
unsigned pressed=0,campaign_page=0,campaign_story=0,g_zone=0,trader_choice=0;
bool campaign_open=false,campaign_cleared_dialog=false,campaign_focused=true,campaign_is_stash=false,campaign_is_road=false,road_focused=false;
struct Road{unsigned flags=0;}road_encounter;
VitaGarbagePopulation population;bool campaign_is_population=false;int population_focused=-1;
unsigned population_dialog_npc=0,population_dialog_kind=0;
std::array<std::vector<std::string>,4>population_pages={std::vector<std::string>{"help","ready"},std::vector<std::string>{"thanks"},std::vector<std::string>{"stop"},std::vector<std::string>{"lore"}};
bool any_dialog=false,menu_consumed_input=false,diagnostic_toggle=false,interact_pressed=true;
bool farm_cleared=true,dialog_consumed_input=false,trader_dialog_open=false,trader_confirmed=false;
std::vector<std::string> north_pages={"first","second","third","fourth","last"},attack_pages,campaign_pages,road_pages;
void tick(){
 if(false){}
 #include "campaign_input.inc"
}
int main(){
 inventory.grant_starting_equipment();
 // Active USB reward conversation must keep its input.
 any_dialog=true;tick();assert(!campaign_open&&!dialog_consumed_input);
 any_dialog=false;menu_consumed_input=true;tick();assert(!campaign_open);
 menu_consumed_input=false;tick();assert(campaign_open&&campaign_page==0);
 // Closing early does not unlock the next mission.
 pressed=SCE_CTRL_CIRCLE;tick();assert(!campaign_open&&campaign_story==0);
 pressed=0;tick();assert(campaign_open);
 for(unsigned i=1;i<5;++i){tick();assert(campaign_open&&campaign_page==i&&campaign_story==0);}
 tick();assert(!campaign_open&&campaign_story==1);
 // UI allocation failure leaves normal talk/trade available.
 campaign_story=0;trader_ui.ready=false;tick();assert(!campaign_open&&trader_dialog_open&&trader_confirmed);
 trader_ui.ready=true;road_focused=true;campaign_focused=false;campaign_story=1;road_pages={"thanks","info"};
 tick();assert(campaign_open&&campaign_is_road);
 tick();assert(campaign_open);tick();
 assert(!campaign_open&&campaign_story==1&&(road_encounter.flags&4));
 // The population side quest never advances the main story. Circle cancels without accepting.
 road_focused=false;population_focused=0;campaign_story=3;population.ready=true;
 tick();assert(campaign_open&&campaign_is_population);
 pressed=SCE_CTRL_CIRCLE;tick();assert(!campaign_open&&!(population.flags&PopulationBesHelp));
 pressed=0;tick();tick();tick();assert(!campaign_open&&(population.flags&PopulationBesHelp)&&campaign_story==3);
 for(auto&a:population.bes.guards)a.health=0;
 const auto cash=inventory.money();tick();tick();assert(inventory.money()==cash+2000&&campaign_story==3);
 tick();tick();assert(inventory.money()==cash+2000);
 population_focused=1;tick();tick();assert(population.flags&PopulationDutyTalked);
 // Actual production branch: cancellation retains the quest case; full dialogue rewards once.
 population_focused=-1;campaign_open=false;campaign_focused=true;g_zone=4;campaign_story=8;
 assert(inventory.receive_institute_documents());
 const auto before=inventory.money();tick();assert(campaign_open);
 pressed=SCE_CTRL_CIRCLE;tick();assert(!campaign_open&&campaign_story==8&&inventory.count(VitaInventoryItem::InstituteDocuments));
 pressed=0;tick();while(campaign_open)tick();
 assert(campaign_story==9&&!inventory.count(VitaInventoryItem::InstituteDocuments)&&inventory.money()==before+10000);
 assert(pda_history.events[0].id==10&&pda_history.events[0].seconds==123);
 tick();while(campaign_open)tick();assert(inventory.money()==before+10000);

}
