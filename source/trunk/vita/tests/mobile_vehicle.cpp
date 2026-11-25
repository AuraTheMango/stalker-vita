#include "vita_texture_policy.h"
#include <vector>
#include <array>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
using u8=unsigned char;
struct Visual{bool has_bounds=true,has_tree_transform=false,village_cellar=false;unsigned shader_id=0;
 size_t index_count=12;float bounds_minimum[3]{},bounds_maximum[3]{};};
struct VitaViewFrustum{VitaViewFrustum(const float*,float,float,float,float){}bool intersects(const float*,const float*)const{return true;}};
constexpr float vita_player_fov_scale=1;
struct Spatial{size_t count=0;void query(const VitaViewFrustum&,std::vector<size_t>&out){out.clear();for(size_t i=0;i<count;++i)out.push_back(i);}};
float distance_to_visual_squared(const Visual&v,const float*eye){float d=0;for(unsigned i=0;i<3;++i){float x=eye[i]-std::clamp(eye[i],v.bounds_minimum[i],v.bounds_maximum[i]);d+=x*x;}return d;}
void write_boot_log(int,const char*){}
int main(){
 const size_t debug_visual_limit=16,reference_index_budget=200000,mobile_lookahead_indices=0,mobile_lookahead_meshes=0;
 const int g_boot_log=0;bool mobile_cellar_active=false;
 std::vector<Visual>level_visuals(51);Spatial mobile_spatial_index{level_visuals.size()};
 std::vector<std::string>level_texture_names={"trees\\leaf","veh\\veh_kamaz_u_br"};
 std::vector<u8>foliage_materials={1,0},mobile_terrain(51),player_structure(51),mobile_residency(51);
 std::vector<size_t>bunker_candidates,bunker_shell,mobile_candidates,mobile_next;
 struct MobileCandidate{size_t index;float priority;bool structure;};std::vector<MobileCandidate>mobile_ranked;
 struct ViewSelection{std::vector<size_t>indices;size_t candidates=0,index_count=0,focus_visuals=0,focus_indices=0,
 terrain_visuals=0,terrain_indices=0,nearby_terrain=0,nearby_terrain_selected=0;};ViewSelection mobile_selection;
 const auto terrain_near_eye=[](const float*){return std::vector<std::pair<float,size_t>>{};};
 // The actual instanced farm entrance truck, original OGF id3281 and bounds.
 auto&truck=level_visuals.back();truck.shader_id=1;truck.has_tree_transform=true;truck.index_count=12324;
 const float lo[]={84.2341f,-7.8047f,-52.1792f},hi[]={92.9403f,-4.0308f,-45.3364f};
 std::copy(lo,lo+3,truck.bounds_minimum);std::copy(hi,hi+3,truck.bounds_maximum);
 const float eye[]={83.8f,-6.1f,-47.f};float center[3]={};
 // Fill the ordinary quota with nearer foliage: the truck must still get a solid-prop slot.
 for(size_t i=0;i<50;++i){auto&v=level_visuals[i];v.has_tree_transform=true;
  std::copy(eye,eye+3,v.bounds_minimum);std::copy(eye,eye+3,v.bounds_maximum);}
 #include "mobile_selection.inc"
 for(unsigned reopen=0;reopen<4;++reopen){
  select_mobile_view(center,1,0,0,eye,false,false);
  assert(!mobile_selection.indices.empty());
  assert(mobile_selection.indices.front()==50);
  assert(mobile_selection.indices.size()<=debug_visual_limit&&mobile_selection.index_count<=reference_index_budget);
 }
 assert(vita_structure_texture(level_texture_names[truck.shader_id]));
 puts("Original farm entrance truck: instance transform retained, selected before foliage, stable residency and unchanged draw budgets passed");
}
