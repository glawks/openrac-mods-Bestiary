// SPDX-License-Identifier: GPL-3.0-or-later
#include "ship_registry.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace spacevoyages;
namespace {
unsigned checks{};
void require(bool pass,const char* why){++checks;if(!pass){std::fprintf(stderr,"ship registry: %s\n",why);std::exit(1);}}
struct Fixture {
 space_voyages_ship_vertex_v1 vertices[3]={{{0,0,0},{0,0,1},{0,0}},{{1,0,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0,1}}};
 std::uint32_t indices[3]={0,1,2};std::uint8_t pixel[4]={119,57,201,255};
 space_voyages_ship_mount_v1 mount{{-1,0,0},{-1,0,0},.2f,.8f};
 space_voyages_ship_mesh_v1 mesh{sizeof(mesh),vertices,3,indices,3,pixel,1,1,0,.5f};
 space_voyages_ship_definition_v1 definition{sizeof(definition),"test.scout","Scout","Esploratore",SPACE_VOYAGES_SHIP_GREEN,&mesh,1,&mount,1,{1,1,1,1},nullptr,nullptr,nullptr,nullptr};
};
}
int main(){
 ShipRegistry registry;Fixture f;std::uint32_t token=99;
 require(registry.add(&f.definition,&token,true)==SPACE_VOYAGES_SHIP_BUSY&&token==99,"busy never borrows or changes output");
 require(registry.add(&f.definition,&token,false)==SPACE_VOYAGES_SHIP_OK&&token,"valid authored ship registers");
 const auto first=token;const auto* entry=registry.find(token);require(entry&&entry->base==ShipIdentity::Green&&entry->meshes.size()==1,"canonical base remains independent from render entry");
 require(registry.effect_slot(token)>=ship_profile_count&&registry.effect_slot(token)<ship_effect_slot_count,"provider hardpoints cannot overwrite canonical slots");
 f.vertices[1].position[0]=42;f.pixel[0]=0;f.indices[0]=2;f.mount.radius=9;
 require(entry->meshes[0].vertices[1].position[0]==1&&entry->meshes[0].rgba[0]==119&&entry->meshes[0].indices[0]==0&&entry->mounts.mounts[0].radius==.2f,"geometry pixels topology and mounts deeply copied");
 require(registry.add(&f.definition,&token,false)==SPACE_VOYAGES_SHIP_DUPLICATE&&token==first&&entry->meshes[0].rgba[0]==119,"first namespaced ID wins deterministically");
 require(registry.remove(token,true)==SPACE_VOYAGES_SHIP_BUSY&&registry.find(token),"busy removal preserves all resources");
 space_voyages_ship_context_v1 context{sizeof(context),2,ship_bit(ShipIdentity::Red),unsigned(ShipIdentity::Red),0,1,-1};
 require(!registry.allowed(*entry,context),"missing canonical ownership denies provider even without gate");context.owned_base_mask|=ship_bit(ShipIdentity::Green);
 require(registry.allowed(*entry,context)&&registry.accept(*entry,context),"null hooks allow owned canonical base");
 require(registry.remove(first,false)==SPACE_VOYAGES_SHIP_OK&&!registry.find(first),"owner token removes exactly its copied entry");
 require(registry.remove(first,false)==SPACE_VOYAGES_SHIP_NOT_FOUND,"stale tokens cannot remove later entries");
 struct State {ShipRegistry* registry;std::uint32_t token{};bool saw_busy{},saw_gate{},saw_event{};} state{&registry};
 Fixture hooks;hooks.definition.user=&state;
 hooks.definition.available=+[](void* user,const space_voyages_ship_context_v1*){auto& s=*static_cast<State*>(user);s.saw_gate=true;s.saw_busy=s.registry->remove(s.token,false)==SPACE_VOYAGES_SHIP_BUSY;return 1;};
 hooks.definition.before_select=+[](void*,const space_voyages_ship_context_v1*){return 0;};
 hooks.definition.event=+[](void* user,std::uint32_t kind,const space_voyages_ship_context_v1*){auto& s=*static_cast<State*>(user);s.saw_event=kind==SPACE_VOYAGES_SHIP_SELECTED;s.saw_busy=s.saw_busy&&s.registry->remove(s.token,false)==SPACE_VOYAGES_SHIP_BUSY;};
 require(registry.add(&hooks.definition,&state.token,false)==SPACE_VOYAGES_SHIP_OK&&state.token!=first,"reused storage gets a new token");entry=registry.find(state.token);
 require(registry.allowed(*entry,context)&&state.saw_gate&&state.saw_busy&&!registry.in_callback(),"availability hook cannot mutate registry reentrantly");
 require(!registry.accept(*entry,context),"before_select can veto selection");registry.notify(*entry,SPACE_VOYAGES_SHIP_SELECTED,context);
 require(state.saw_event&&state.saw_busy&&!registry.in_callback(),"events use the same callback mutation guard");
 require(registry.remove(state.token,false)==SPACE_VOYAGES_SHIP_OK,"callback ownership released afterward");
 for(int kind=0;kind<14;++kind){Fixture invalid;
  switch(kind){case 0:invalid.definition.size=1;break;case 1:invalid.definition.id="ship_531";break;case 2:invalid.definition.base_identity=9;break;
   case 3:invalid.definition.name_en="bad\nname";break;case 4:invalid.mesh.index_count=2;break;case 5:invalid.indices[1]=7;break;
   case 6:invalid.vertices[0].position[0]=std::numeric_limits<float>::quiet_NaN();break;case 7:invalid.vertices[0].normal[2]=0;break;
   case 8:invalid.mesh.width=1025;break;case 9:invalid.mesh.alpha_mode=3;break;case 10:invalid.mount.direction[0]=0;break;
   case 11:invalid.mount.radius=-1;break;case 12:invalid.definition.exhaust_color[3]=3;break;case 13:invalid.definition.mesh_count=9;break;}
  token=99;require(registry.add(&invalid.definition,&token,false)==SPACE_VOYAGES_SHIP_INVALID&&token==99,"invalid definitions reject atomically");
 }
 Fixture oversized;oversized.mesh.vertex_count=32769;
 require(registry.add(&oversized.definition,&token,false)==SPACE_VOYAGES_SHIP_INVALID,"oversize counts rejected before caller buffer reads");
 char ids[8][24]{};std::uint32_t owned[8]{};
 for(unsigned i=0;i<8;++i){Fixture one;std::snprintf(ids[i],sizeof ids[i],"capacity.ship%u",i);one.definition.id=ids[i];require(registry.add(&one.definition,&owned[i],false)==SPACE_VOYAGES_SHIP_OK,"bounded eight slots fill");}
 Fixture ninth;require(registry.add(&ninth.definition,&token,false)==SPACE_VOYAGES_SHIP_CAPACITY,"ninth ship rejected without replacement");
 require(registry.remove(owned[3],false)==SPACE_VOYAGES_SHIP_OK&&registry.add(&ninth.definition,&token,false)==SPACE_VOYAGES_SHIP_OK,"explicit removal reclaims bounded slot");
 for(unsigned i=0;i<8;++i)if(i!=3)require(registry.find(owned[i]),"other owner tokens preserved");
 {
  ShipRegistry memory;Fixture large;std::vector<std::uint8_t> pixels(1024*1024*4,255);
  large.mesh.width=large.mesh.height=1024;large.mesh.rgba=pixels.data();char names[8][24]{};std::uint32_t tokens[8]{};
  for(unsigned i=0;i<7;++i){std::snprintf(names[i],sizeof names[i],"memory.ship%u",i);large.definition.id=names[i];require(memory.add(&large.definition,&tokens[i],false)==SPACE_VOYAGES_SHIP_OK,"bounded global texture budget accepts seven four-MiB ships");}
  large.definition.id="memory.eighth";token=99;
  require(memory.add(&large.definition,&token,false)==SPACE_VOYAGES_SHIP_CAPACITY&&token==99,"global byte budget includes geometry and rejects atomic overflow");
  require(memory.remove(tokens[0],false)==SPACE_VOYAGES_SHIP_OK&&memory.add(&large.definition,&token,false)==SPACE_VOYAGES_SHIP_OK,"removal reclaims global byte budget");
  space_voyages_ship_mesh_v1 parts[]={large.mesh,large.mesh};large.definition.id="memory.too-large";large.definition.meshes=parts;large.definition.mesh_count=2;
  ShipRegistry per_ship;require(per_ship.add(&large.definition,&token,false)==SPACE_VOYAGES_SHIP_CAPACITY,"per-ship byte budget rejects two full-size textures plus geometry");
 }
 std::printf("Ship registry: %u checks passed\n",checks);return 0;
}
