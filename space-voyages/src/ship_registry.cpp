// SPDX-License-Identifier: GPL-3.0-or-later
#include "ship_registry.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace spacevoyages {
namespace {
bool bounded_text(const char* text,std::size_t limit,bool identifier=false){
 if(!text)return false;bool dot=false;
 for(std::size_t i=0;i<=limit;++i){
  const unsigned char c=static_cast<unsigned char>(text[i]);
  if(!c)return i>0&&(!identifier||dot);
  if(i==limit)return false;
  if(identifier){if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return false;dot=dot||c=='.';}
  else if(c<32||c>126)return false;
 }
 return false;
}
bool finite3(const float* v,float extent){for(unsigned i=0;i<3;++i)if(!std::isfinite(v[i])||std::abs(v[i])>extent)return false;return true;}
struct CallbackScope {bool& flag;explicit CallbackScope(bool& value):flag(value){flag=true;}~CallbackScope(){flag=false;}};
}
int ShipRegistry::add(const space_voyages_ship_definition_v1* src,std::uint32_t* token,bool busy){
 if(busy||in_callback_)return SPACE_VOYAGES_SHIP_BUSY;
 if(!src||!token||src->size<sizeof(*src)||!bounded_text(src->id,63,true)||
    !bounded_text(src->name_en,40)||!bounded_text(src->name_it,40)||
    !ship_identity_from_stable_id(src->base_identity)||!src->meshes||!src->mesh_count||
    src->mesh_count>SPACE_VOYAGES_SHIP_MESHES_MAX||src->mount_count>SPACE_VOYAGES_SHIP_MOUNTS_MAX||
    (src->mount_count&&!src->mounts))return SPACE_VOYAGES_SHIP_INVALID;
 Entry* free=nullptr;std::size_t total=0;
 for(auto& entry:entries_){if(entry.token){if(entry.id==src->id)return SPACE_VOYAGES_SHIP_DUPLICATE;total+=entry.bytes;}else if(!free)free=&entry;}
 if(!free||!next_token_)return SPACE_VOYAGES_SHIP_CAPACITY;
 // Validate all ranges/counts before allocation. These are size bounds, not a
 // sandbox for invalid caller pointers; providers share the native process.
 std::size_t vertices=0,indices=0,bytes=0;
 for(std::uint32_t i=0;i<src->mesh_count;++i){const auto& mesh=src->meshes[i];
  if(mesh.size<sizeof(mesh)||!mesh.vertices||!mesh.indices||!mesh.rgba||!mesh.vertex_count||!mesh.index_count||mesh.index_count%3||
     mesh.vertex_count>32768||mesh.index_count>98304||!mesh.width||!mesh.height||mesh.width>1024||mesh.height>1024||
     mesh.alpha_mode>2||!std::isfinite(mesh.alpha_cutoff)||mesh.alpha_cutoff<0||mesh.alpha_cutoff>1)return SPACE_VOYAGES_SHIP_INVALID;
  vertices+=mesh.vertex_count;indices+=mesh.index_count;
  bytes+=std::size_t(mesh.vertex_count)*sizeof(Vertex)+std::size_t(mesh.index_count)*4+std::size_t(mesh.width)*mesh.height*4;
  if(vertices>32768||indices>98304||bytes>per_ship_bytes||total+bytes>total_bytes)return SPACE_VOYAGES_SHIP_CAPACITY;
  for(std::uint32_t v=0;v<mesh.vertex_count;++v){const auto& a=mesh.vertices[v];
   if(!finite3(a.position,100)||!finite3(a.normal,1.01f)||a.normal[0]*a.normal[0]+a.normal[1]*a.normal[1]+a.normal[2]*a.normal[2]<.000001f||
      !std::isfinite(a.uv[0])||!std::isfinite(a.uv[1])||std::abs(a.uv[0])>16||std::abs(a.uv[1])>16)return SPACE_VOYAGES_SHIP_INVALID;
  }
  for(std::uint32_t j=0;j<mesh.index_count;++j)if(mesh.indices[j]>=mesh.vertex_count)return SPACE_VOYAGES_SHIP_INVALID;
 }
 for(float color:src->exhaust_color)if(!std::isfinite(color)||color<0||color>2)return SPACE_VOYAGES_SHIP_INVALID;
 for(std::uint32_t i=0;i<src->mount_count;++i){const auto& m=src->mounts[i];
  if(!finite3(m.position,100)||!finite3(m.direction,1.01f)||m.direction[0]*m.direction[0]+m.direction[1]*m.direction[1]+m.direction[2]*m.direction[2]<.000001f||
     !std::isfinite(m.radius)||!std::isfinite(m.length)||m.radius<=0||m.radius>100||m.length<=0||m.length>100)return SPACE_VOYAGES_SHIP_INVALID;
 }
 Entry candidate;candidate.token=next_token_;candidate.base=*ship_identity_from_stable_id(src->base_identity);
 candidate.id=src->id;candidate.name_en=src->name_en;candidate.name_it=src->name_it;
 candidate.group="svcustom"+std::to_string(candidate.token);candidate.bytes=bytes;
 candidate.user=src->user;candidate.available=src->available;candidate.before_select=src->before_select;candidate.event=src->event;
 candidate.mounts.count=src->mount_count;std::copy(src->exhaust_color,src->exhaust_color+4,candidate.mounts.color.begin());
 for(std::uint32_t i=0;i<src->mount_count;++i){const auto& m=src->mounts[i];candidate.mounts.mounts[i]={{m.position[0],m.position[1],m.position[2]},{m.direction[0],m.direction[1],m.direction[2]},m.radius,m.length};}
 for(std::uint32_t i=0;i<src->mesh_count;++i){const auto& src_mesh=src->meshes[i];MeshAsset mesh;
  mesh.id=candidate.group+"_part"+std::to_string(i);mesh.texture_key=mesh.id;mesh.width=int(src_mesh.width);mesh.height=int(src_mesh.height);
  mesh.alpha=static_cast<AlphaMode>(src_mesh.alpha_mode);mesh.alpha_cutoff=src_mesh.alpha_cutoff;
  mesh.indices.assign(src_mesh.indices,src_mesh.indices+src_mesh.index_count);
  mesh.rgba.assign(src_mesh.rgba,src_mesh.rgba+std::size_t(src_mesh.width)*src_mesh.height*4);mesh.vertices.reserve(src_mesh.vertex_count);
  for(std::uint32_t v=0;v<src_mesh.vertex_count;++v){const auto& a=src_mesh.vertices[v];Vertex b{};std::copy(a.position,a.position+3,b.position);std::copy(a.normal,a.normal+3,b.normal);std::copy(a.uv,a.uv+2,b.uv);mesh.vertices.push_back(b);}
  candidate.meshes.push_back(std::move(mesh));
 }
 *free=std::move(candidate);*token=next_token_++;return SPACE_VOYAGES_SHIP_OK;
}
int ShipRegistry::remove(std::uint32_t token,bool busy){
 if(busy||in_callback_)return SPACE_VOYAGES_SHIP_BUSY;
 for(auto& entry:entries_)if(token&&entry.token==token){entry={};return SPACE_VOYAGES_SHIP_OK;}
 return SPACE_VOYAGES_SHIP_NOT_FOUND;
}
const ShipRegistry::Entry* ShipRegistry::find(std::uint32_t token)const noexcept{for(const auto& entry:entries_)if(token&&entry.token==token)return &entry;return nullptr;}
std::size_t ShipRegistry::effect_slot(std::uint32_t token)const noexcept{for(std::size_t i=0;i<entries_.size();++i)if(token&&entries_[i].token==token)return ship_profile_count+i;return ship_effect_slot_count;}
bool ShipRegistry::allowed(const Entry& entry,const space_voyages_ship_context_v1& state){
 if(!(state.owned_base_mask&ship_bit(entry.base))||in_callback_)return false;
 if(!entry.available)return true;CallbackScope guard(in_callback_);try{return entry.available(entry.user,&state)!=0;}catch(...){return false;}
}
bool ShipRegistry::accept(const Entry& entry,const space_voyages_ship_context_v1& state){
 if(in_callback_)return false;if(!entry.before_select)return true;CallbackScope guard(in_callback_);try{return entry.before_select(entry.user,&state)!=0;}catch(...){return false;}
}
void ShipRegistry::notify(const Entry& entry,std::uint32_t event,const space_voyages_ship_context_v1& state){
 if(!entry.event||in_callback_)return;CallbackScope guard(in_callback_);try{entry.event(entry.user,event,&state);}catch(...){}
}
}
