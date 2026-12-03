// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_renderer.hpp"
#include "flight_presentation.hpp"
#include "health_meter.hpp"
#include "render_math.hpp"
#include "waypoint.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
namespace spacevoyages {
namespace {
using Matrix=render_math::Matrix;
constexpr Vec3 staging{20000,20000,20000};
constexpr float hud_scale=448.f/416.f;
constexpr float radar_x=450.f,radar_y=350.f,radar_size=102.f;
// The glass is about 33 units wide from its centre to the inner rim.
constexpr float radar_contact_limit=30.f;
constexpr int radar_dot_side=16;
void check(int result,const char* operation){if(result!=OPENRAC_OK)throw std::runtime_error(std::string("Official renderer: ")+operation+" refused ("+std::to_string(result)+")");}
bool safe_relative(const std::string& value){const auto p=std::filesystem::u8path(value);if(value.empty()||p.is_absolute()||value.find(':')!=std::string::npos||value.find('\\')!=std::string::npos)return false;for(const auto& part:p)if(part==".."||part==".")return false;return true;}
std::uint32_t color(float r,float g,float b,float a=1){const auto c=[](float v){return std::uint32_t(std::clamp(v,0.f,1.f)*255+.5f);};return c(r)<<24|c(g)<<16|c(b)<<8|c(a);}
std::vector<unsigned char> radar_dot_pixels(){
 std::vector<unsigned char> pixels(radar_dot_side*radar_dot_side*4,255);
 const float centre=(radar_dot_side-1)*.5f;
 for(int y=0;y<radar_dot_side;++y)for(int x=0;x<radar_dot_side;++x){
  const float coverage=std::clamp(centre-std::hypot(float(x)-centre,float(y)-centre),0.f,1.f);
  pixels[std::size_t(y*radar_dot_side+x)*4+3]=static_cast<unsigned char>(coverage*255.f+.5f);
 }
 return pixels;
}
std::uint32_t crc(const unsigned char* bytes,std::size_t count){std::uint32_t value=~0u;for(std::size_t i=0;i<count;++i){value^=bytes[i];for(int j=0;j<8;++j)value=(value>>1)^(0xedb88320u&std::uint32_t(-int(value&1)));}return ~value;}
void be(std::vector<unsigned char>& out,std::uint32_t v){for(int i=3;i>=0;--i)out.push_back(static_cast<unsigned char>(v>>(8*i)));}
void chunk(std::vector<unsigned char>& out,const char* name,const std::vector<unsigned char>& bytes){be(out,std::uint32_t(bytes.size()));const auto begin=out.size();out.insert(out.end(),name,name+4);out.insert(out.end(),bytes.begin(),bytes.end());be(out,crc(out.data()+begin,bytes.size()+4));}
// Providers give copied RGBA8 pixels. The stock native loader requires PNGs
// beside its GLB (embedded glTF image bufferViews are not decoded by SDK42).
// Stored DEFLATE blocks keep this tiny writer independent of graphics/libpng.
void png(const std::filesystem::path& path,const MeshAsset& mesh){
 std::vector<unsigned char> rows;rows.reserve(mesh.rgba.size()+std::size_t(mesh.height));
 for(int y=0;y<mesh.height;++y){rows.push_back(0);const auto at=std::size_t(y)*std::size_t(mesh.width)*4;rows.insert(rows.end(),mesh.rgba.begin()+std::ptrdiff_t(at),mesh.rgba.begin()+std::ptrdiff_t(at+std::size_t(mesh.width)*4));}
 std::vector<unsigned char> compressed{0x78,0x01};for(std::size_t at=0;at<rows.size();){const auto n=std::min<std::size_t>(65535,rows.size()-at);compressed.push_back(at+n==rows.size()?1:0);compressed.push_back(static_cast<unsigned char>(n));compressed.push_back(static_cast<unsigned char>(n>>8));const auto inverse=std::uint16_t(~std::uint16_t(n));compressed.push_back(static_cast<unsigned char>(inverse));compressed.push_back(static_cast<unsigned char>(inverse>>8));compressed.insert(compressed.end(),rows.begin()+std::ptrdiff_t(at),rows.begin()+std::ptrdiff_t(at+n));at+=n;}
 std::uint32_t a=1,b=0;for(auto value:rows){a=(a+value)%65521;b=(b+a)%65521;}be(compressed,b<<16|a);
 std::vector<unsigned char> out{137,80,78,71,13,10,26,10},header;be(header,std::uint32_t(mesh.width));be(header,std::uint32_t(mesh.height));header.insert(header.end(),{8,6,0,0,0});chunk(out,"IHDR",header);chunk(out,"IDAT",compressed);chunk(out,"IEND",{});
 std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(out.data()),std::streamsize(out.size()));if(!file)throw std::runtime_error("Cannot write authored provider texture");
}
void le(std::ofstream& out,std::uint32_t value){unsigned char bytes[4];for(unsigned i=0;i<4;++i)bytes[i]=static_cast<unsigned char>(value>>(i*8));out.write(reinterpret_cast<const char*>(bytes),4);}
std::string provider_glb(const std::filesystem::path& root,const std::string&,const ShipRegistry::Entry& entry){
 const auto relative="assets/ship-provider-runtime/provider-"+std::to_string(entry.token);const auto directory=root/std::filesystem::u8path(relative);std::filesystem::create_directories(directory);
 std::vector<unsigned char> binary;std::ostringstream views,accessors,primitives,materials,images,textures,samplers;
 views.imbue(std::locale::classic());accessors.imbue(std::locale::classic());accessors<<std::setprecision(9);
 unsigned view_count=0,accessor_count=0;const auto append=[&](const void* data,std::size_t bytes){while(binary.size()%4)binary.push_back(0);const auto offset=binary.size();const auto* first=static_cast<const unsigned char*>(data);binary.insert(binary.end(),first,first+bytes);if(view_count)views<<',';views<<"{\"buffer\":0,\"byteOffset\":"<<offset<<",\"byteLength\":"<<bytes<<'}';return view_count++;};
 for(std::size_t part=0;part<entry.meshes.size();++part){const auto& mesh=entry.meshes[part];const auto name="part-"+std::to_string(part)+".png";png(directory/name,mesh);
  std::vector<float> positions,normals,uv,colors;for(const auto& v:mesh.vertices){positions.insert(positions.end(),v.position,v.position+3);normals.insert(normals.end(),v.normal,v.normal+3);uv.insert(uv.end(),v.uv,v.uv+2);colors.insert(colors.end(),v.color,v.color+4);}
  Vec3 lower{1e20f,1e20f,1e20f},upper{-1e20f,-1e20f,-1e20f};for(const auto& v:mesh.vertices){lower.x=std::min(lower.x,v.position[0]);lower.y=std::min(lower.y,v.position[1]);lower.z=std::min(lower.z,v.position[2]);upper.x=std::max(upper.x,v.position[0]);upper.y=std::max(upper.y,v.position[1]);upper.z=std::max(upper.z,v.position[2]);}
  const unsigned base=accessor_count;const auto attribute=[&](unsigned view,unsigned component,std::size_t count,const char* type,bool bounds=false){if(accessor_count)accessors<<',';accessors<<"{\"bufferView\":"<<view<<",\"componentType\":"<<component<<",\"count\":"<<count<<",\"type\":\""<<type<<'"';if(bounds)accessors<<",\"min\":["<<lower.x<<','<<lower.y<<','<<lower.z<<"],\"max\":["<<upper.x<<','<<upper.y<<','<<upper.z<<']';accessors<<'}';++accessor_count;};
  attribute(append(positions.data(),positions.size()*4),5126,mesh.vertices.size(),"VEC3",true);attribute(append(normals.data(),normals.size()*4),5126,mesh.vertices.size(),"VEC3");attribute(append(uv.data(),uv.size()*4),5126,mesh.vertices.size(),"VEC2");attribute(append(colors.data(),colors.size()*4),5126,mesh.vertices.size(),"VEC4");attribute(append(mesh.indices.data(),mesh.indices.size()*4),5125,mesh.indices.size(),"SCALAR");
  if(part){primitives<<',';materials<<',';images<<',';textures<<',';samplers<<',';}
  primitives<<"{\"attributes\":{\"POSITION\":"<<base<<",\"NORMAL\":"<<base+1<<",\"TEXCOORD_0\":"<<base+2<<",\"COLOR_0\":"<<base+3<<"},\"indices\":"<<base+4<<",\"material\":"<<part<<'}';
  materials<<"{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":"<<part<<"},\"metallicFactor\":0,\"roughnessFactor\":1},\"doubleSided\":true,\"alphaMode\":\""<<(mesh.alpha==AlphaMode::Blend?"BLEND":mesh.alpha==AlphaMode::Mask?"MASK":"OPAQUE")<<"\",\"alphaCutoff\":"<<mesh.alpha_cutoff<<'}';images<<"{\"uri\":\""<<name<<"\"}";textures<<"{\"sampler\":"<<part<<",\"source\":"<<part<<'}';samplers<<"{\"wrapS\":"<<mesh.wrap_s<<",\"wrapT\":"<<mesh.wrap_t<<'}';
 }
 std::ostringstream doc;doc<<"{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],\"meshes\":[{\"primitives\":["<<primitives.str()<<"]}],\"materials\":["<<materials.str()<<"],\"images\":["<<images.str()<<"],\"textures\":["<<textures.str()<<"],\"samplers\":["<<samplers.str()<<"],\"accessors\":["<<accessors.str()<<"],\"bufferViews\":["<<views.str()<<"],\"buffers\":[{\"byteLength\":"<<binary.size()<<"}]}";
 auto json=doc.str();while(json.size()%4)json+=' ';while(binary.size()%4)binary.push_back(0);
 std::ofstream out(directory/"ship.glb",std::ios::binary);le(out,0x46546c67);le(out,2);le(out,std::uint32_t(28+json.size()+binary.size()));le(out,std::uint32_t(json.size()));le(out,0x4e4f534a);out.write(json.data(),std::streamsize(json.size()));le(out,std::uint32_t(binary.size()));le(out,0x004e4942);out.write(reinterpret_cast<const char*>(binary.data()),std::streamsize(binary.size()));if(!out)throw std::runtime_error("Cannot write authored provider mesh");return relative+"/ship.glb";
}
Matrix staged(Matrix m,Vec3 origin,float scale){for(std::size_t column=0;column<3;++column)for(std::size_t row=0;row<3;++row)m[column*4+row]*=scale;m[12]=staging.x+(m[12]-origin.x)*scale;m[13]=staging.y+(m[13]-origin.y)*scale;m[14]=staging.z+(m[14]-origin.z)*scale;return m;}
Matrix axis_model(Vec3 position,Vec3 axis,float angle,float scale){axis=unit(axis);const float c=std::cos(angle),s=std::sin(angle),t=1-c;const float x=axis.x,y=axis.y,z=axis.z;return {scale*(t*x*x+c),scale*(t*x*y+s*z),scale*(t*x*z-s*y),0,scale*(t*x*y-s*z),scale*(t*y*y+c),scale*(t*y*z+s*x),0,scale*(t*x*z+s*y),scale*(t*y*z-s*x),scale*(t*z*z+c),0,position.x,position.y,position.z,1};}
}
struct OfficialRenderer::Impl {
 struct Mesh {std::string path;float gain=1;int prop=-1;};
 struct Slot {int prop=-1;float gain=1;bool visible{};};
 struct Text {float x{},y{},height{};std::uint32_t color{};std::string value;bool centered{};};
 struct Rect {float x{},y{},w{},h{};std::uint32_t color{};};
 struct Image {int id=-1;float x{},y{},w{},h{},angle{};std::uint32_t color=0xffffffff;float u{},v{},uw=1,vh=1;};
 struct Sprite {Image image;Vec3 position{},left{},up{};float radius{};};
 struct RadarContact {float x{},y{},diameter{};std::uint32_t color{};};
 struct Frame {std::uint64_t serial{};std::vector<Text> text;std::vector<Rect> rectangles;std::vector<Image> images;std::vector<Sprite> sprites;std::vector<RadarContact> radar_contacts;std::string waypoint;Vec3 waypoint_position{};bool backdrop{};float black{};};
 const openrac_api* api;openrac_mod* mod;const SceneAssets& assets;const ShipRegistry& registry;
 std::filesystem::path root;std::string prefix;std::map<std::string,Mesh> meshes;std::vector<int> owned_props,owned_images;
 std::array<std::vector<Slot>,2> rocks;std::vector<Slot> bolts,flames;
 std::array<int,128> health{};int radar=-1,radar_dot=-1,hit=-1,explosion=-1,impact=-1,rock_explosion=-1;std::array<int,3> reticle{{-1,-1,-1}};
 Vec3 origin{};float scene_scale=.25f;
 bool configured{},begun{},camera_owned{},air_owned{},suspended{},engine_flames{};HudLanguage language=HudLanguage::English;ControlLabels controls{};Stats stats{};
 std::shared_ptr<const Frame> frame;std::atomic<float> aspect{4.f/3.f};std::atomic<std::uint64_t> presented{};std::uint64_t serial{};
 explicit Impl(const openrac_api* a,openrac_mod* m,const SceneAssets& data,const ShipRegistry& r):api(a),mod(m),assets(data),registry(r){health.fill(-1);}
 int picture(const std::vector<unsigned char>& rgba,int width,int height){if(rgba.empty())return -1;openrac_overlay_image src{};src.size=sizeof src;src.width=width;src.height=height;src.rgba=rgba.data();src.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;const int id=api->overlay_image_create(mod,&src);if(id<0)throw std::runtime_error("Official overlay image budget exhausted");owned_images.push_back(id);return id;}
 int sprite_picture(const EffectSprite& sprite,bool native_alpha=false){auto rgba=sprite.rgba;if(native_alpha)for(std::size_t i=3;i<rgba.size();i+=4)rgba[i]=static_cast<unsigned char>(std::min(255,(int(rgba[i])*255+64)/128));return picture(rgba,sprite.width,sprite.height);}
 Slot create(const std::string& id,bool required){auto found=meshes.find(id);if(found==meshes.end()){if(required)throw std::runtime_error("Missing official mesh: "+id);return {};}
  const int prop=api->prop_create(mod,found->second.path.c_str());if(prop<0){if(required)throw std::runtime_error("Native prop budget exhausted for "+id);return {};}
  owned_props.push_back(prop);return {prop,found->second.gain,false};}
 void place(int prop,const Matrix& model,float gain=1,std::array<float,4> tint={1,1,1,1},unsigned blend=OPENRAC_PROP_OPAQUE){if(prop<0)return;openrac_prop_pose pose{};pose.size=sizeof pose;pose.flags=OPENRAC_PROP_MATRIX|OPENRAC_PROP_TINT;const auto matrix=staged(model,origin,scene_scale);std::copy(matrix.begin(),matrix.end(),pose.matrix);for(unsigned i=0;i<3;++i)pose.tint[i]=tint[i]*gain;pose.tint[3]=tint[3];pose.blend=blend;check(api->prop_pose(mod,prop,&pose),"prop pose");}
 void visible(Slot& slot,bool value){if(slot.prop>=0&&slot.visible!=value){check(api->prop_hide(mod,slot.prop,value?0:1),"prop visibility");slot.visible=value;}}
 void hide_all(){for(auto id:owned_props)api->prop_hide(mod,id,1);for(auto& pool:rocks)for(auto& slot:pool)slot.visible=false;for(auto& slot:bolts)slot.visible=false;for(auto& slot:flames)slot.visible=false;}
 void camera(const CameraState& c){const auto matrix=render_math::model({},c.yaw,c.pitch,c.roll,1);openrac_camera out{};out.size=sizeof out;out.eye[0]=staging.x+(c.position.x-origin.x)*scene_scale;out.eye[1]=staging.y+(c.position.y-origin.y)*scene_scale;out.eye[2]=staging.z+(c.position.z-origin.z)*scene_scale;for(int i=0;i<3;++i){out.forward[i]=matrix[std::size_t(i)];out.left[i]=matrix[std::size_t(i+4)];out.up[i]=matrix[std::size_t(i+8)];}check(api->camera_set(mod,&out),"camera");camera_owned=true;check(api->camera_fov(mod,c.fov*180.f/pi),"camera field of view");}
 void space_air(){
  if(!api->scene_air||air_owned)return;
  // Keep the planet's atmospheric haze out of the distant star dome.
  openrac_air air{};
  air.size=sizeof air;
  air.flags=OPENRAC_AIR_FOG|OPENRAC_AIR_BACKGROUND;
  air.fog_far=1000.f;
  air.weight=1.f;
  check(api->scene_air(mod,&air),"space atmosphere");
  air_owned=true;
 }
 void release(){
  if(air_owned){api->scene_air(mod,nullptr);air_owned=false;}
  if(camera_owned){api->camera_fov(mod,0);api->camera_set(mod,nullptr);camera_owned=false;}
  api->camera_visibility_bypass(mod,0);api->hud_hide(mod,0);
 }
 Vec3 world(Vec3 point)const{return staging+(point-origin)*scene_scale;}
 void text(Frame& f,float x,float y,std::string value,float size=14,std::uint32_t tint=0xa0baffff,bool center=false){f.text.push_back({x,y*hud_scale,size*hud_scale,tint,std::move(value),center});}
 void image(Frame& f,int id,float x,float y,float w,float h,std::uint32_t tint=0xffffffff){if(id>=0)f.images.push_back({id,x,y*hud_scale,w,h*hud_scale,0,tint});}
 void rect(Frame& f,float x,float y,float w,float h,std::uint32_t tint){f.rectangles.push_back({x,y*hud_scale,w,h*hud_scale,tint});}
 void effect(Frame& f,int image,const EffectSprite& sprite,Vec3 at,const CameraState& camera,float radius,float opacity,float seconds){if(image<0||opacity<=0)return;const auto basis=render_math::model({},camera.yaw,camera.pitch,camera.roll,1);Image view;view.id=image;view.color=color(1,1,1,opacity);const unsigned columns=std::max(1u,sprite.columns),rows=std::max(1u,sprite.rows),count=std::max(1u,sprite.frames);const unsigned index=std::min(count-1,unsigned(std::max(0.f,seconds)*sprite.fps));view.u=float(index%columns)/columns;view.v=float(index/columns)/rows;view.uw=1.f/columns;view.vh=1.f/rows;f.sprites.push_back({view,world(at),{basis[4],basis[5],basis[6]},{basis[8],basis[9],basis[10]},radius*scene_scale});}
};
OfficialRenderer::OfficialRenderer(const openrac_api* api,openrac_mod* mod,const SceneAssets& assets,const ShipRegistry& registry):impl_(std::make_unique<Impl>(api,mod,assets,registry)){}
OfficialRenderer::~OfficialRenderer(){close();}
void OfficialRenderer::configure(const std::filesystem::path& root,const std::string& prefix){auto& p=*impl_;if(p.begun)throw std::runtime_error("Official renderer configure while live");if(!safe_relative(prefix))throw std::runtime_error("Invalid official asset prefix");p.root=std::filesystem::absolute(root);p.prefix=prefix;p.meshes.clear();std::ifstream input(p.root/std::filesystem::u8path(prefix)/"native-assets.tsv");if(!input)throw std::runtime_error("Native SDK assets are missing");std::string line;unsigned rows=0;while(std::getline(input,line)){if(++rows>2048)throw std::runtime_error("Excessive official asset manifest");std::istringstream row(line);std::string kind,id,path;if(!(row>>kind)||kind[0]=='#')continue;if(kind!="mesh")continue;if(!(row>>id>>path)||!safe_relative(path)||p.meshes.count(id))throw std::runtime_error("Invalid official mesh record");float gain=1;row>>gain;if(!std::isfinite(gain)||gain<1||gain>2)throw std::runtime_error("Invalid native RGB normalization");const auto file=p.root/std::filesystem::u8path(prefix)/std::filesystem::u8path(path);if(!std::filesystem::is_regular_file(file))throw std::runtime_error("Native SDK model file is missing");p.meshes[id]={prefix+"/"+path,gain,-1};}p.configured=true;}
bool OfficialRenderer::supports_ship(ShipIdentity identity)const noexcept{const auto* profile=ship_profile(identity);return profile&&impl_->configured&&(identity!=ShipIdentity::Original||impl_->assets.original_ship.available)&&impl_->meshes.count(profile->asset_id)!=0;}
bool OfficialRenderer::initialized()const noexcept{return impl_->begun;}
void OfficialRenderer::set_language(HudLanguage language)noexcept{impl_->language=language;}
void OfficialRenderer::set_control_labels(const ControlLabels& labels)noexcept{impl_->controls=labels;}
void OfficialRenderer::begin(const VoyageController& voyage,bool engine_flames){auto& p=*impl_;if(p.begun){resume();return;}if(!p.configured)throw std::runtime_error("Official renderer has not been configured");p.engine_flames=engine_flames;
 try{
  // Every immutable group has one native model handle. Ship variants are warmed
  // before entry; visibility changes never create or upload meshes per tick.
  for(const auto& entry:p.registry.entries())if(entry.token){const auto path=provider_glb(p.root,p.prefix,entry);p.meshes[entry.group]={path,1,-1};}
  const auto acquire=[&](const std::string& id){auto& mesh=p.meshes.at(id);if(mesh.prop<0)mesh.prop=p.create(id,true).prop;};
  acquire("space_sky");for(std::size_t i=0;i<voyage.catalog_count();++i)acquire(voyage.catalog_data()[i].asset_id);
  for(const auto& profile:ship_profiles)if(supports_ship(profile.identity))acquire(profile.asset_id);
  for(const auto& entry:p.registry.entries())if(entry.token)acquire(entry.group);
  if(p.meshes.count("projectile_laser"))for(std::size_t i=0;i<projectile_slots;++i){auto slot=p.create("projectile_laser",false);if(slot.prop<0)break;p.bolts.push_back(slot);}
  if(engine_flames&&p.meshes.count("flame"))for(std::size_t i=0;i<flame_slots;++i){auto slot=p.create("flame",false);if(slot.prop<0)break;p.flames.push_back(slot);}
  // Public cap is global. Essential objects own their slots first; remaining
  // asteroid slots grow symmetrically and gracefully stop at another mod's cap.
  if(voyage.asteroid_layout())for(std::size_t i=0;i<asteroid_slots_per_variant;++i)for(unsigned variant=0;variant<2;++variant){auto slot=p.create("asteroid_"+std::to_string(variant),false);if(slot.prop>=0)p.rocks[variant].push_back(slot);}
  p.radar=p.picture(p.assets.radar_rgba,128,128);
  p.radar_dot=p.picture(radar_dot_pixels(),radar_dot_side,radar_dot_side);
  for(std::size_t i=0;i<3;++i)p.reticle[i]=p.sprite_picture(p.assets.reticle[i],true);
  p.hit=p.sprite_picture(p.assets.ship_effects.hit);p.explosion=p.sprite_picture(p.assets.ship_effects.explosion);p.impact=p.sprite_picture(p.assets.projectile_effects.impact);p.rock_explosion=p.sprite_picture(p.assets.projectile_effects.explosion);
  const auto& meter=p.assets.health_meter;if(!meter.indices.empty())for(std::size_t stage=0;stage<p.health.size();++stage){const unsigned threshold=std::min(253u,2+unsigned(stage)*2);std::vector<unsigned char> rgba(meter.indices.size()*4);for(std::size_t i=0;i<meter.indices.size();++i){const auto index=meter.indices[i];if(index>=2&&index>=threshold){rgba[i*4+3]=255;}else std::copy_n(meter.palette_rgba.data()+std::size_t(index)*4,4,rgba.data()+i*4);}p.health[stage]=p.picture(rgba,meter.width,meter.height);}
  p.begun=true;p.suspended=false;check(p.api->hud_hide(p.mod,1),"hide native HUD");check(p.api->camera_visibility_bypass(p.mod,1),"native visibility bypass");p.space_air();
 }catch(...){close();throw;}
}
void OfficialRenderer::suspend(){auto& p=*impl_;if(!p.begun)return;p.suspended=true;p.hide_all();p.release();std::atomic_store(&p.frame,std::shared_ptr<const Impl::Frame>{});}
void OfficialRenderer::resume(){auto& p=*impl_;if(!p.begun)return;p.suspended=false;check(p.api->hud_hide(p.mod,1),"resume HUD ownership");check(p.api->camera_visibility_bypass(p.mod,1),"resume native visibility");p.space_air();}
void OfficialRenderer::close()noexcept{auto& p=*impl_;std::atomic_store(&p.frame,std::shared_ptr<const Impl::Frame>{});try{p.release();}catch(...){}for(auto id:p.owned_props)try{p.api->prop_remove(p.mod,id);}catch(...){}for(auto id:p.owned_images)try{p.api->overlay_image_destroy(p.mod,id);}catch(...){}p.owned_props.clear();p.owned_images.clear();for(auto& mesh:p.meshes)mesh.second.prop=-1;for(auto& pool:p.rocks)pool.clear();p.bolts.clear();p.flames.clear();p.begun=p.suspended=false;p.stats={};p.health.fill(-1);p.radar=p.radar_dot=p.hit=p.explosion=p.impact=p.rock_explosion=-1;p.reticle.fill(-1);}
std::uint64_t OfficialRenderer::presentation_serial()const noexcept{return impl_->serial;}
std::uint64_t OfficialRenderer::presented_serial()const noexcept{return impl_->presented.load();}
const OfficialRenderer::Stats& OfficialRenderer::last_stats()const noexcept{return impl_->stats;}
void OfficialRenderer::update(const VoyageController& voyage,const FlightState& flight,ShipIdentity identity,bool paused,float entry_progress,float approach_progress,float seconds,const ShipDamageState* damage,int waypoint,bool map_available,bool map_backdrop,const ShipPauseMenu* menu,std::uint32_t token){
 auto& p=*impl_;if(!p.begun||p.suspended)return;p.stats={};p.origin=flight.position;p.stats.props=unsigned(p.owned_props.size());const auto* profile=ship_profile(identity);if(!profile||!supports_ship(identity))throw std::runtime_error("Unsupported native ship presentation");
 const auto* custom=p.registry.find(token);if(token&&(!custom||custom->base!=identity))throw std::runtime_error("Invalid native provider selection");
 const auto& hull=damage?*damage:voyage.ship_damage();const bool entry=voyage.phase()==Phase::Departure;const auto camera=entry?presentation::space_entry_camera(flight,entry_progress):flight.camera;p.camera(camera);
 auto frame=std::make_shared<Impl::Frame>();frame->serial=++p.serial;frame->backdrop=map_backdrop;
 const auto place_group=[&](const std::string& id,const Matrix& transform,std::array<float,4> tint=std::array<float,4>{1,1,1,1}){auto found=p.meshes.find(id);if(found==p.meshes.end()||found->second.prop<0)throw std::runtime_error("Unprepared native group: "+id);p.place(found->second.prop,transform,found->second.gain,tint);check(p.api->prop_hide(p.mod,found->second.prop,0),"show model group");};
 place_group("space_sky",render_math::model(camera.position,0,0,0,3000));
 for(std::size_t i=0;i<voyage.catalog_count();++i){const auto& destination=voyage.catalog_data()[i];place_group(destination.asset_id,render_math::model(destination.position,0,0,0,destination.radius));}
 // Canonical identity determines simulation/native landing; the optional token
 // replaces only the selected prepared model and its own engine mounts.
 for(const auto& canonical:ship_profiles){auto found=p.meshes.find(canonical.asset_id);if(found!=p.meshes.end()&&found->second.prop>=0)p.api->prop_hide(p.mod,found->second.prop,1);}
 for(const auto& provider:p.registry.entries())if(provider.token){auto found=p.meshes.find(provider.group);if(found!=p.meshes.end()&&found->second.prop>=0)p.api->prop_hide(p.mod,found->second.prop,1);}
 const auto ship_model=render_math::model(flight.position,flight.model_yaw,flight.model_pitch,flight.model_roll,1);
 if(!hull.destroyed||p.assets.ship_effects.explosion.rgba.empty()||hull.destruction_progress<.08f)place_group(custom?custom->group:profile->asset_id,ship_model);
 const auto& combat=voyage.combat();
 if(const auto* layout=voyage.asteroid_layout()){
  const auto& asteroids=layout->asteroids();const auto& deaths=combat.destroyed_seconds();const auto& alive=combat.alive_mask();const auto& flashes=combat.hit_flashes();
  std::array<std::vector<std::pair<float,std::size_t>>,2> visible;
  for(std::size_t i=0;i<asteroids.size();++i){const auto& rock=asteroids[i];if(rock.variant>=2)continue;const bool gone=i<deaths.size()&&deaths[i]>=0&&seconds>=deaths[i];if(gone||(i<alive.size()&&!alive[i]&&i>=deaths.size()))continue;const auto offset=rock.position-camera.position;const float distance=length_squared(offset);if(distance>1000.f*1000.f)continue;const auto basis=render_math::model({},camera.yaw,camera.pitch,camera.roll,1);const float depth=dot(offset,{basis[0],basis[1],basis[2]}),extent=std::tan(camera.fov*.5f)*std::max(0.f,depth);if(depth+rock.radius<=0||std::abs(dot(offset,{basis[4],basis[5],basis[6]}))>extent*p.aspect.load()+rock.radius||std::abs(dot(offset,{basis[8],basis[9],basis[10]}))>extent+rock.radius)continue;visible[rock.variant].push_back({distance,i});}
  for(unsigned variant=0;variant<2;++variant){auto& candidates=visible[variant];const auto count=std::min(candidates.size(),p.rocks[variant].size());std::partial_sort(candidates.begin(),candidates.begin()+std::ptrdiff_t(count),candidates.end());
   for(std::size_t slot=0;slot<p.rocks[variant].size();++slot){auto& out=p.rocks[variant][slot];if(slot>=count){p.visible(out,false);continue;}const auto index=candidates[slot].second;const auto& rock=asteroids[index];std::array<float,4> tint{1,1,1,1};if(index<flashes.size()){const auto& flash=flashes[index];if(seconds>=flash.begin_seconds&&seconds<flash.end_seconds){const float hit=std::clamp(float(flash.end_seconds-seconds)/AsteroidHitFlash::duration_seconds,0.f,1.f);tint={1+hit,1+hit*.3f,1,1};}}
    p.place(out.prop,axis_model(rock.position,rock.rotation_axis,rock.rotation_phase+rock.angular_speed*seconds,rock.radius),out.gain,tint);p.visible(out,true);++p.stats.asteroids;
   }
  }
 }
 std::size_t bolt_count=0;const auto ship_slot=std::min<std::size_t>(profile->slot,2);
 for(const auto& projectile:combat.projectiles()){
  if(bolt_count>=p.bolts.size())break;if(!projectile.id||seconds<projectile.birth_seconds||seconds>projectile.birth_seconds+projectile.lifetime||(projectile.retired_seconds>=0&&seconds>=projectile.retired_seconds))continue;
  const auto velocity=projectile.velocity;const auto at=projectile.birth_position+velocity*float(seconds-projectile.birth_seconds);const float distance=length(at-projectile.birth_position);const auto& effects=p.assets.projectile_effects;const float progress=std::clamp(distance/std::max(.0001f,effects.bolt_growth_distance),0.f,1.f);const float scale=effects.bolt_scales[ship_slot]*(1+(effects.bolt_growth[ship_slot]-1)*progress);const auto axis=unit(velocity);const float yaw=std::atan2(axis.y,axis.x),pitch=std::asin(std::clamp(axis.z,-1.f,1.f));auto matrix=render_math::model(at,yaw,pitch,0,1);for(unsigned i=4;i<12;++i)matrix[i]*=scale;auto& slot=p.bolts[bolt_count++];p.place(slot.prop,matrix,slot.gain);p.visible(slot,true);++p.stats.projectiles;
 }
 for(std::size_t i=bolt_count;i<p.bolts.size();++i)p.visible(p.bolts[i],false);
 const auto& mounts=custom?custom->mounts:p.assets.ship_effects.ships[profile->slot];std::size_t flame_count=0;
 if(p.engine_flames&&!hull.destroyed){for(std::size_t i=0;i<mounts.count&&flame_count<p.flames.size();++i){const auto& mount=mounts.mounts[i];const Vec3 at=weapon_local_to_world(mount.position,flight,true),axis=unit(weapon_local_to_world(mount.direction,flight,false));const auto scale=ship_effects_math::flame_scale(flight.boost_fraction,seconds,float(i)*2.399963f);auto transform=render_math::model(at,std::atan2(axis.y,axis.x),std::asin(std::clamp(axis.z,-1.f,1.f)),0,1);for(unsigned j=0;j<4;++j)transform[j]*=mount.length*scale.length;for(unsigned j=4;j<12;++j)transform[j]*=mount.radius*scale.radius;auto tint=mounts.color;for(unsigned j=0;j<3;++j)tint[j]*=scale.intensity;auto& slot=p.flames[flame_count++];p.place(slot.prop,transform,slot.gain,tint,OPENRAC_PROP_ADD);p.visible(slot,true);++p.stats.thrusters;}}
 for(std::size_t i=flame_count;i<p.flames.size();++i)p.visible(p.flames[i],false);
 if(map_backdrop){std::atomic_store(&p.frame,std::shared_ptr<const Impl::Frame>(frame));return;}
 const float hud_alpha=entry?presentation::entry_hud(entry_progress):1.f;const auto fade=color(1,1,1,.875f*hud_alpha);
 if(voyage.asteroid_damage_enabled()&&p.health[0]>=0){const int threshold=health_meter::palette_threshold(hull.hud_hull,float(hull.max_hull));const auto stage=std::min<std::size_t>(127,std::size_t((threshold-2+1)/2));p.image(*frame,p.health[stage],radar_x,radar_y,radar_size*hud_scale,radar_size,fade);}
 p.image(*frame,p.radar,radar_x,radar_y,radar_size*hud_scale,radar_size,fade);
 const bool navigation=voyage.phase()==Phase::FreeFlight&&!hull.destroyed&&!paused;
 const float heading_sin=std::sin(flight.yaw),heading_cos=std::cos(flight.yaw);
 frame->radar_contacts.reserve(voyage.catalog_count());
 for(std::size_t i=0;i<voyage.catalog_count();++i){
  const auto& destination=voyage.catalog_data()[i];
  const auto delta=destination.position-flight.position;
  float x=(heading_sin*delta.x-heading_cos*delta.y)*.075f;
  float y=-(heading_cos*delta.x+heading_sin*delta.y)*.075f;
  const float distance=std::hypot(x,y);
  if(distance>radar_contact_limit){x*=radar_contact_limit/distance;y*=radar_contact_limit/distance;}
  const bool selected=voyage.candidate()==&destination;
  const auto tint=voyage.destination_unlocked(destination.level)
      ?color(selected?.8f:.5f,selected?.9f:.7f,1,hud_alpha)
      :color(.48f,.49f,.51f,.85f*hud_alpha);
  frame->radar_contacts.push_back({x,y,selected?5.4f:4.2f,tint});
 }
 if(navigation&&map_available)p.text(*frame,19,23,p.language==HudLanguage::Italian?"SELECT Mappa":"SELECT Map",12);
 if(navigation)if(const auto* target=active_waypoint(voyage,waypoint)){frame->waypoint=std::string(p.language==HudLanguage::Italian?"Rotta - ":"Waypoint - ")+std::string(hud_destination_name(*target,p.language));frame->waypoint_position=p.world(target->position);p.text(*frame,256,23,frame->waypoint,13,0xffdb70ff,true);}
 if(voyage.phase()==Phase::FreeFlight)if(const auto* candidate=voyage.candidate()){const auto prompt=destination_prompt(*candidate,voyage.candidate_unlocked(),p.language);p.text(*frame,256,372,prompt,16,0xa0baffff,true);p.stats.prompt_candidate=candidate->level;p.stats.prompt_alpha=1;p.stats.prompt_y=372*hud_scale;p.stats.prompt_x=256;for(unsigned char glyph:prompt)if(glyph!=32)++p.stats.prompt_glyphs;}
 if(combat.state().armed&&!hull.destroyed&&voyage.phase()==Phase::FreeFlight){const auto* weapon=combat.active_weapon();if(weapon&&weapon->count){Vec3 origin{},aim{};for(std::size_t i=0;i<weapon->count;++i){origin=origin+weapon->muzzles[i].position;aim=aim+weapon->muzzles[i].direction;}origin=weapon_local_to_world(origin/float(weapon->count),flight,true);const auto velocity=weapon_local_to_world(unit(aim),flight,false)*combat.assets().projectile_speed+direction(flight.yaw,flight.pitch)*flight.speed;const auto target=origin+unit(velocity)*23.f;
  for(std::size_t i=0;i<p.reticle.size();++i)if(p.reticle[i]>=0){Impl::Image image;image.id=p.reticle[i];image.w=image.h=(i==2?8.f:32.f)*hud_scale;image.color=color(.25f,1,.25f,hud_alpha);frame->sprites.push_back({image,p.world(target),{},{},0});}}}
 if(hull.destroyed){p.effect(*frame,p.explosion,p.assets.ship_effects.explosion,flight.position,camera,4.2f*(1+hull.destruction_progress*1.8f),(1-hull.destruction_progress)*(1-hull.destruction_progress),hull.destruction_progress);}else p.effect(*frame,p.hit,p.assets.ship_effects.hit,flight.position,camera,2.8f,hull.hit_flash,1-hull.hit_flash);
 for(const auto& event:combat.events())if(event.id&&seconds>=event.scene_seconds){const float age=float(seconds-event.scene_seconds);const bool destroyed=event.kind==SpaceCombatEventKind::Destroyed;const float duration=destroyed?.8f:.3f;if(age>=duration)continue;p.effect(*frame,destroyed?p.rock_explosion:p.impact,destroyed?p.assets.projectile_effects.explosion:p.assets.projectile_effects.impact,event.position,camera,destroyed?std::max(2.f,event.radius)*(1+age):1.6f,1-age/duration,age);++p.stats.effects;}
 frame->black=hull.destroyed?health_meter::destruction_black(hull.destruction_progress):entry?presentation::entry_black(entry_progress):(voyage.phase()==Phase::Approach||voyage.phase()==Phase::Arrival)?presentation::approach_black(approach_progress):0;
 if(paused){p.rect(*frame,0,0,512,416,0x00000090);p.text(*frame,256,55,std::string(hud_text(p.language).pause),22,0xe0e0ffff,true);
  unsigned row=0;const auto choice=[&](std::string name,bool focused,bool equipped){if(row>=8)return;const float y=105+float(row++)*27;if(focused)p.rect(*frame,125,y-3,262,25,0x253c60ff);p.text(*frame,140,y,std::move(name),14,focused?0xe5d592ff:0xa0baffff);if(equipped)p.text(*frame,360,y,std::string(ship_pause_text(p.language).equipped),10,0xffffffff);};
  if(menu){for(const auto& canonical:ship_profiles)if(menu->available&ship_bit(canonical.identity))choice(std::string(ship_name(canonical.identity,p.language)),!menu->custom_cursor&&menu->cursor==canonical.identity,!token&&identity==canonical.identity);for(std::size_t i=0;i<menu->custom_count;++i)choice(menu->custom[i].name,menu->custom_cursor==menu->custom[i].token,token==menu->custom[i].token);}
  p.text(*frame,256,365,std::string(ship_pause_text(p.language).resume),13,0xa0baffff,true);
 }
 std::atomic_store(&p.frame,std::shared_ptr<const Impl::Frame>(frame));
}
void OfficialRenderer::overlay(const openrac_overlay* out)const{
 auto& p=*impl_;const auto frame=std::atomic_load(&p.frame);if(!frame||!out||out->size<offsetof(openrac_overlay,aspect)+sizeof out->aspect)return;
 const float aspect=std::isfinite(out->aspect)&&out->aspect>.1f?out->aspect:4.f/3.f;
 p.aspect.store(aspect);
 const auto image=[&](const Impl::Image& item){if(item.id<0)return;if(item.u==0&&item.v==0&&item.uw==1&&item.vh==1){out->image(out->context,item.id,item.x,item.y,item.w,item.h,item.angle,item.color);return;}const float half_width=item.w*.5f*512.f/(448.f*std::max(.1f,out->aspect)),half_height=item.h*.5f;const float xy[8]={item.x-half_width,item.y-half_height,item.x+half_width,item.y-half_height,item.x-half_width,item.y+half_height,item.x+half_width,item.y+half_height};const float uv[8]={item.u,item.v,item.u+item.uw,item.v,item.u,item.v+item.vh,item.u+item.uw,item.v+item.vh};out->image_quad(out->context,item.id,xy,uv,item.color);};
 if(!frame->backdrop){
  if(out->set_blend)out->set_blend(out->context,OPENRAC_OVERLAY_BLEND_ADD);
  for(const auto& sprite:frame->sprites){float x{},y{};const float world[3]={sprite.position.x,sprite.position.y,sprite.position.z};if(!out->project(out->context,world,&x,&y))continue;auto item=sprite.image;item.x=x;item.y=y;if(sprite.radius>0){const auto side=sprite.position+sprite.left*sprite.radius;const float point[3]={side.x,side.y,side.z};float sx{},sy{};if(!out->project(out->context,point,&sx,&sy))continue;item.w=std::max(1.f,std::hypot(sx-x,sy-y)*2*448.f*std::max(.1f,out->aspect)/512.f);item.h=item.w;}image(item);}
  if(out->set_blend)out->set_blend(out->context,OPENRAC_OVERLAY_BLEND_ALPHA);
  for(const auto& item:frame->images)image(item);
  // The SDK's overlay image sizes use vertical units. Convert the contact
  // offsets into the same physical space before adding them to the dial centre.
  const float radar_x_scale=hud_scale*512.f/(448.f*aspect);
  for(const auto& contact:frame->radar_contacts){
   const float size=contact.diameter*hud_scale;
   out->image(out->context,p.radar_dot,radar_x+contact.x*radar_x_scale,
              (radar_y+contact.y)*hud_scale,size,size,0,contact.color);
  }
  if(!frame->waypoint.empty()){const float world[3]={frame->waypoint_position.x,frame->waypoint_position.y,frame->waypoint_position.z};float x{},y{};if(out->project(out->context,world,&x,&y)){out->rect(out->context,x-5,y-5,10,2,0xffdb70ff);out->rect(out->context,x-5,y+3,10,2,0xffdb70ff);out->rect(out->context,x-5,y-5,2,10,0xffdb70ff);out->rect(out->context,x+3,y-5,2,10,0xffdb70ff);}}
  for(const auto& rect:frame->rectangles)out->rect(out->context,rect.x,rect.y,rect.w,rect.h,rect.color);
  for(const auto& text:frame->text){const float x=text.centered?text.x-out->text_width(out->context,text.height,text.value.c_str())*.5f:text.x;out->text(out->context,x,text.y,text.height,text.color,text.value.c_str());}
  if(frame->black>0)out->rect(out->context,0,0,512,448,color(0,0,0,frame->black));
 }
 p.presented.store(frame->serial);
}
}
