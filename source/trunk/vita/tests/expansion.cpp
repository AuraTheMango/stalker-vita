
#include "vita_save.cpp"
#include "vita_pda.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
int main(int argc,char**argv){
 assert(argc==3);
 VitaSaveState legacy;assert(read_vita_save(argv[1],legacy));assert(legacy.story<=7&&legacy.zone<4);
 const auto bytes=encode(legacy,23);assert(bytes.size()==43824);
 uint64_t gen=0;VitaSaveState state;assert(decode_record(bytes,state,gen)&&gen==23);
 state.story=7;VitaInventory inv;assert(inv.restore(state.inventory));assert(inv.receive_strelok_flash()||inv.count(VitaInventoryItem::StrelokFlash));
 state.inventory=inv.state();
 assert(inv.receive_institute_documents());assert(!inv.receive_institute_documents());
 assert(!inv.remove(VitaInventoryItem::InstituteDocuments,1));
 state.story=8;state.inventory=inv.state();state.pda.discover(0);state.pda.discover(24);state.pda.record(9,123);
 state.pda.rank_points=17;state.pda.shots=31;state.pda.hostile_kills=5;state.pda.mutant_kills=1;
 state.mutants.initialized=true;state.mutants.health[0]=0;
 const auto record=encode(state,24);VitaSaveState restored;
 assert(decode_record(record,restored,gen)&&restored.inventory.items[24]==1&&restored.pda.knows(0));
 assert(restored.pda.events[0].seconds==123&&restored.pda.shots==31&&restored.pda.rank_points==17&&restored.mutants.health[0]==0);
 for(size_t i=0;i<record.size();i+=103){auto bad=record;bad[i]^=1;assert(!decode_record(bad,restored,gen));}
 std::filesystem::create_directories(argv[2]);assert(write_vita_slot(argv[2],1,state));assert(read_vita_slot(argv[2],1,restored));
 state.zone=2;state.flags|=SaveSurface;state.ground=0;state.stance=0;state.eye={0,1.7f,0};state.needs_landing=false;
 // A return to Garbage uses the real legacy remembered map.
 VitaSaveState garbage,bar,back;
 assert(change_vita_zone(state,vita_zone_exits[3],garbage));
 assert(change_vita_zone(garbage,vita_zone_exits[8],bar)&&bar.zone==4&&bar.guards[0]==0);
 assert(bar.inventory.items[24]&&bar.pda.shots==31&&!bar.mutants.health[0]);
 assert(!vita_exit_allowed(vita_zone_exits[8],7));
 assert(vita_exit_allowed(vita_zone_exits[8],8));
 assert(change_vita_zone(bar,vita_zone_exits[9],back)&&back.zone==1);
 assert(inv.deliver_institute_documents());assert(!inv.deliver_institute_documents());
 VitaPdaHistory history;history.killed(false,false,1);history.killed(false,true,4);history.killed(true,false,2);
 assert(VitaPdaHistory::kill_points(299)==1&&VitaPdaHistory::kill_points(300)==2&&VitaPdaHistory::kill_points(600)==3&&VitaPdaHistory::kill_points(900)==4);
 assert(history.score()==7&&history.hostile_kills==1&&history.mutant_kills==1&&history.friendly_kills==1);
 VitaPdaSnapshot snap;snap.story=8;snap.history=state.pda;snap.equipment=snap.door_open=snap.wolf=snap.scouts=snap.cleared=true;
 const auto doc=build_vita_pda_document(snap,{{"PM","PM article"}});
 bool dated=false;for(const auto&page:doc.pages[size_t(VitaPdaTab::Journal)])if(page.title=="0h 2m 3s")dated=true;
 assert(dated);assert(!doc.pages[size_t(VitaPdaTab::Ranking)].empty());
 printf("Legacy save migration, 43824-byte v10 record, corruption checks, quest item/reward, Bar roundtrip and dated PDA passed\n");
}
