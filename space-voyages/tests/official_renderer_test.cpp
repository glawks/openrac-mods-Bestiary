// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_renderer.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <vector>
using namespace spacevoyages;
namespace {
unsigned checks{},creates{},poses{},image_creates{},image_deletes{},removed{},text_draws{},rect_draws{};int next_prop{},next_image=1,cap=256,hud{},bypass{};
std::map<int,std::string> paths;std::map<int,openrac_prop_pose> placed;std::map<int,bool> hidden;
openrac_camera camera{};bool camera_owned{},air_owned{};float fov{};
struct RadarDraw {float x,y,w,h;};
int radar_image_id{},radar_dot_id{};
RadarDraw radar_draw{};
std::vector<RadarDraw> dots;
void require(bool pass,const char* why){++checks;if(!pass){std::fprintf(stderr,"official renderer: %s\n",why);std::exit(1);}}
int create(openrac_mod*,const char* path){if(int(paths.size())>=cap)return -1;const int id=next_prop++;paths[id]=path;hidden[id]=true;++creates;return id;}
int pose(openrac_mod*,int id,const openrac_prop_pose* value){require(paths.count(id)!=0,"poses use live owned public prop handles");placed[id]=*value;hidden[id]=false;++poses;return 0;}
int hide(openrac_mod*,int id,int value){if(!paths.count(id))return -1;hidden[id]=value!=0;return 0;}
int remove(openrac_mod*,int id){require(paths.erase(id)==1,"prop removed exactly once");++removed;return 0;}
int set_camera(openrac_mod*,const openrac_camera* value){camera_owned=value!=nullptr;if(value)camera=*value;return 0;}
int set_fov(openrac_mod*,float value){if(!camera_owned)return -1;fov=value;return 0;}
int set_hud(openrac_mod*,int value){hud=value;return 0;}int set_bypass(openrac_mod*,int value){bypass=value;return 0;}
int set_air(openrac_mod*,const openrac_air* air){
 air_owned=air!=nullptr;
 if(air)require(air->flags==(OPENRAC_AIR_FOG|OPENRAC_AIR_BACKGROUND)&&air->fog_thickness==0&&air->weight==1,
                "the origin's fog and background are overridden only for space");
 return OPENRAC_OK;
}
int image(openrac_mod*,const openrac_overlay_image* value){
 require(value->width>0&&value->height>0&&value->rgba,"overlay uploads have complete copied CPU pixels");
 const int id=next_image++;
 ++image_creates;
 if(!radar_image_id&&value->width==128&&value->height==128)radar_image_id=id;
 if(value->width==16&&value->height==16){
  radar_dot_id=id;
  require(value->flags==OPENRAC_OVERLAY_IMAGE_SMOOTH&&value->rgba[3]==0&&value->rgba[(8*16+8)*4+3]==255,
          "radar contact is a smooth round sprite with transparent corners");
 }
 return id;
}
int destroy_image(openrac_mod*,int){++image_deletes;return 0;}
void rect(void*,float,float,float,float,std::uint32_t){++rect_draws;}void text(void*,float,float,float,std::uint32_t,const char*){++text_draws;}
float width(void*,float height,const char* s){return float(std::char_traits<char>::length(s))*height*.5f;}
void draw_image(void*,int id,float x,float y,float w,float h,float,std::uint32_t){
 if(id==radar_image_id)radar_draw={x,y,w,h};
 if(id==radar_dot_id)dots.push_back({x,y,w,h});
}
void quad(void*,int,const float*,const float*,std::uint32_t){}
int project(void*,const float*,float* x,float* y){*x=256;*y=224;return 1;}int blend(void*,std::uint32_t){return 1;}
}
int main(){
 openrac_api api{};api.prop_create=create;api.prop_pose=pose;api.prop_hide=hide;api.prop_remove=remove;api.camera_set=set_camera;api.camera_fov=set_fov;api.hud_hide=set_hud;api.camera_visibility_bypass=set_bypass;api.scene_air=set_air;api.overlay_image_create=image;api.overlay_image_destroy=destroy_image;
 const auto root=std::filesystem::temp_directory_path()/("space-official-renderer-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(root/"assets/native-sdk42/models");
 const auto& catalog=galaxy_catalog();std::ofstream index(root/"assets/native-sdk42/native-assets.tsv");index<<"format 1\n";
 auto mesh=[&](const std::string& id,int gain=1){index<<"mesh "<<id<<" models/"<<id<<".glb "<<gain<<"\n";std::ofstream(root/"assets/native-sdk42/models"/(id+".glb"))<<"synthetic handle fixture; native bytes tested separately";};
 for(const auto& item:catalog)mesh(item.asset_id,item.kind==DestinationKind::Planet?1:2);
 for(const auto* name:{"space_sky","ship_531","ship_532","ship_533","flame","asteroid_0","asteroid_1","projectile_laser"})mesh(name);index.close();
 SceneAssets assets;assets.full_galaxy=true;assets.radar_rgba.assign(128*128*4,255);auto& meter=assets.health_meter;meter.width=meter.height=128;meter.indices.assign(128*128,100);meter.palette_rgba.assign(256*4,255);
 auto& engine=assets.ship_effects.ships[0];engine.count=2;engine.mounts[0]={{-1,.4f,0},{-1,0,0},.2f,.8f};engine.mounts[1]={{-1,-.4f,0},{-1,0,0},.2f,.8f};
 ShipRegistry registry;
 space_voyages_ship_vertex_v1 vertices[]={{{0,0,0},{0,0,1},{0,0}},{{1,0,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0,1}}};const std::uint32_t indices[]={0,1,2};const std::uint8_t pixel[]={11,22,33,255};
 const space_voyages_ship_mesh_v1 authored{sizeof(authored),vertices,3,indices,3,pixel,1,1,0,.5f};const space_voyages_ship_definition_v1 definition{sizeof(definition),"official.scout","Scout","Esploratore",SPACE_VOYAGES_SHIP_GREEN,&authored,1,nullptr,0,{1,1,1,1},nullptr,nullptr,nullptr,nullptr};std::uint32_t token{};require(registry.add(&definition,&token,false)==1,"authored provider registered");
 VoyageController voyage(catalog.data(),catalog.size());voyage.set_asteroids(build_asteroid_layout(catalog.data(),catalog.size()),true);voyage.set_asteroid_damage(true);std::array<bool,19> unlocked{};unlocked.fill(true);require(voyage.begin(1,unlocked)&&voyage.departure_complete(),"unchanged full galaxy controller enters flight");
 OfficialRenderer renderer(&api,nullptr,assets,registry);renderer.configure(root);require(renderer.supports_ship(ShipIdentity::Green)&&!renderer.supports_ship(ShipIdentity::Original),"native cache honors canonical availability and optional Original validation");renderer.begin(voyage,true);
 require(creates<=256&&renderer.initialized()&&hud==1&&bypass==1&&air_owned,"bounded native pools acquire only public prop/HUD capabilities");const auto create_count=creates,image_count=image_creates;auto flight=voyage.presentation_flight();
 renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,1);require(camera_owned&&fov>1&&fov<150,"native camera/FOV held");
 bool saw_ship=false,saw_gain=false;for(const auto& item:placed){const auto& path=paths.at(item.first);if(path.find("ship_531.glb")!=std::string::npos){saw_ship=true;require(item.second.matrix[12]==20000&&item.second.matrix[13]==20000&&item.second.matrix[14]==20000,"floating origin holds hull at stable anchor");require(std::abs(item.second.matrix[0]-.25f*std::cos(flight.model_yaw)*std::cos(flight.model_pitch))<.0001f,"uniform scene scale preserves body transform");}if(path.find("station_blarg")!=std::string::npos){saw_gain=true;require(item.second.tint[0]==2&&item.second.tint[1]==2&&item.second.tint[2]==2&&item.second.tint[3]==1,"power-of-two RGB gain restores original overbright RGB without changing alpha");}}
 require(saw_ship&&saw_gain&&renderer.last_stats().thrusters==2,"canonical groups and own hardpoints are submitted through native props");
 const auto serial=renderer.presentation_serial();require(renderer.presented_serial()<serial,"simulation update cannot acknowledge an unseen frame");openrac_overlay overlay{};overlay.size=sizeof overlay;overlay.aspect=4.f/3;overlay.project=project;overlay.rect=rect;overlay.text=text;overlay.text_width=width;overlay.image=draw_image;overlay.image_quad=quad;overlay.set_blend=blend;renderer.overlay(&overlay);require(renderer.presented_serial()==serial,"native overlay callback acknowledges actual presentation snapshot");
 require(radar_image_id&&radar_dot_id&&dots.size()==catalog.size()&&rect_draws==0,
         "all destinations use radar sprites without rectangular contacts");
 const auto original_dots=dots;
 for(const float aspect:{4.f/3.f,16.f/9.f,16.f/10.f}){
  dots.clear();overlay.aspect=aspect;renderer.overlay(&overlay);
  require(radar_draw.w==radar_draw.h&&dots.size()==catalog.size(),"radar stays square and retains every contact at each aspect ratio");
  for(std::size_t i=0;i<dots.size();++i){
   const auto& dot=dots[i];
   const float dx=(dot.x-radar_draw.x)*448.f*aspect/512.f;
   const float dy=dot.y-radar_draw.y;
   const float original_dx=(original_dots[i].x-radar_draw.x)*448.f*(4.f/3.f)/512.f;
   require(dot.w==dot.h&&std::abs(dx-original_dx)<.001f&&std::abs(dot.y-original_dots[i].y)<.001f,
           "radar offsets and round contact sizes remain consistent as the aspect ratio changes");
   require(std::hypot(dx,dy)+dot.h*.5f<=radar_draw.h*.325f,"the whole contact remains inside the radar glass");
  }
 }
 const auto old_camera=camera;flight.position=flight.position+Vec3{1000,-1000,500};flight.camera.position=flight.camera.position+Vec3{1000,-1000,500};renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,2);require(std::abs(camera.eye[0]-old_camera.eye[0])<.001f&&std::abs(camera.eye[1]-old_camera.eye[1])<.001f&&std::abs(camera.eye[2]-old_camera.eye[2])<.001f,"galaxy translation does not reduce camera/hull precision");
 renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,2,nullptr,-1,false,false,nullptr,token);require(std::filesystem::is_regular_file(root/"assets/ship-provider-runtime/provider-1/ship.glb")&&std::filesystem::is_regular_file(root/"assets/ship-provider-runtime/provider-1/part-0.png"),"copied provider data become independently loadable GLB and external PNG before scene");
 for(unsigned i=0;i<30;++i)renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,float(i)*.02f);require(creates==create_count&&image_creates==image_count,"no prop creation or pixel uploads occur per frame or selection");
 renderer.suspend();require(!camera_owned&&!hud&&!bypass&&!air_owned,"native map suspension releases camera, air and HUD without destroying pools");const auto poses_before=poses;renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,3);require(poses==poses_before,"suspended native map owns the picture");renderer.resume();renderer.update(voyage,flight,ShipIdentity::Green,false,1,0,3);require(camera_owned&&hud==1&&air_owned,"same-level map return reuses existing pools");
 renderer.close();require(paths.empty()&&removed==creates&&image_deletes==image_creates&&!camera_owned&&!hud&&!bypass&&!air_owned&&!renderer.initialized(),"all native resources and world presentation ownership released");
 require(std::filesystem::weakly_canonical(root).parent_path()==std::filesystem::weakly_canonical(std::filesystem::temp_directory_path())&&root.filename().string().find("space-official-renderer-")==0,"cleanup remains inside this test temporary directory");std::filesystem::remove_all(root);std::printf("Official renderer: %u public-SDK lifecycle/transform/pool checks passed; no native pixels claimed\n",checks);return 0;
}
