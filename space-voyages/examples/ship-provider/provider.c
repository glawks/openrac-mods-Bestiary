/* SPDX-License-Identifier: MIT
 * A buildable C99 provider: independently authored geometry, no game asset
 * extraction and no dependency on Space Voyages' C++ internals. */
#include <stddef.h>
#include <string.h>
#include "openrac/openrac_mod.h"
#include "space_voyages_ships.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
OPENRAC_MOD_DEFINE("space-voyages-scout","1.0.0")
static const openrac_api* host;
static openrac_mod* owner;
static const space_voyages_ships_api_v1* ships;
static uint32_t scout;
static int attempted;
static int has_public_field(unsigned minor,size_t bytes){
 return host&&host->size>=bytes&&host->api_major==1&&host->api_minor>=minor;
}
static int valid_ships(const space_voyages_ships_api_v1* table){
 return table&&table->size>=sizeof(*table)&&table->version>=SPACE_VOYAGES_SHIPS_API_VERSION&&
     table->register_ship&&table->unregister_ship&&table->select_ship&&table->get_selection;
}
static const space_voyages_ships_api_v1* discover(void){
 openrac_service found={0};space_voyages_ships_query_fn query=NULL;
 /* Do not read SDK1.42 tail fields on a previous public SDK table. */
 if(has_public_field(42,offsetof(openrac_api,service_find)+sizeof(host->service_find))&&host->service_find){
  found.size=sizeof(found);
  if(host->service_find(owner,SPACE_VOYAGES_SHIPS_SERVICE_NAME,SPACE_VOYAGES_SHIPS_API_VERSION,&found)==OPENRAC_OK&&
     found.size>=sizeof(found)&&found.version>=SPACE_VOYAGES_SHIPS_API_VERSION&&
     found.provider&&found.provider[0]&&found.table_size>=sizeof(space_voyages_ships_api_v1)&&
     valid_ships((const space_voyages_ships_api_v1*)found.table))return (const space_voyages_ships_api_v1*)found.table;
 }
#ifdef _WIN32
 /* The SDK packages this exact library basename. GetModuleHandle never loads
  * another DLL instance; manifest load.after supplies the required ordering. */
 {
  HMODULE module=GetModuleHandleW(L"space_voyages.dll");
  if(module)query=(space_voyages_ships_query_fn)GetProcAddress(module,"openrac_space_voyages_ships_query");
 }
#else
 /* Available when the older host exposes mod exports to the global namespace.
  * Otherwise discovery safely leaves the example inactive; SDK42 is portable. */
 {void* symbol=dlsym(RTLD_DEFAULT,"openrac_space_voyages_ships_query");if(sizeof(query)==sizeof(symbol))memcpy(&query,&symbol,sizeof(query));}
#endif
 {
  const space_voyages_ships_api_v1* table=query?query(SPACE_VOYAGES_SHIPS_API_VERSION):NULL;
  return valid_ships(table)?table:NULL;
 }
}
static int gate(void* user,const space_voyages_ship_context_v1* state){
 (void)user;(void)state;return host->setting_bool(owner,"available");
}
static void selected(void* user,uint32_t event,const space_voyages_ship_context_v1* state){
 (void)user;(void)state;
 if(event==SPACE_VOYAGES_SHIP_SELECTED)host->log(owner,OPENRAC_LOG_INFO,"Authored scout equipped; native landing keeps the canonical Green carrier");
}
static void register_scout(void* user){
 int result;
 /* A small double-sided, faceted arrow. +X is forward and +Z is up. */
 const space_voyages_ship_vertex_v1 vertices[]={
  {{1.4f,0,0},{0,0,1},{1,.5f}},{{-1,-.8f,0},{0,0,1},{0,0}},{{-.6f,0,.4f},{0,0,1},{.2f,.5f}},{{-1,.8f,0},{0,0,1},{0,1}}
 };
 const uint32_t indices[]={0,1,2,0,2,3,0,3,1,1,3,2};
 const uint8_t rgba[]={70,170,235,255};
 const space_voyages_ship_mesh_v1 mesh={sizeof(mesh),vertices,4,indices,12,rgba,1,1,0,.5f};
 const space_voyages_ship_mount_v1 mounts[]={{{-.9f,-.35f,0},{-1,0,0},.12f,.8f},{{-.9f,.35f,0},{-1,0,0},.12f,.8f}};
 const space_voyages_ship_definition_v1 definition={sizeof(definition),"space-voyages-scout.scout","Authored Scout","Esploratore",SPACE_VOYAGES_SHIP_GREEN,&mesh,1,mounts,2,{.6f,.9f,1,1},NULL,gate,NULL,selected};
 (void)user;if(attempted)return;attempted=1;ships=discover();
 if(!ships){
  host->log(owner,OPENRAC_LOG_WARN,"Space Voyages ship service absent; scout stays inactive");return;
 }
 if(!valid_ships(ships)){ships=NULL;return;}
 result=ships->register_ship(&definition,&scout);
 if(result==SPACE_VOYAGES_SHIP_BUSY){attempted=0;return;} /* retry grounded */
 if(result!=SPACE_VOYAGES_SHIP_OK){
  ships=NULL;host->log(owner,OPENRAC_LOG_WARN,"Space Voyages rejected the scout definition");
 }
 /* All local arrays/strings above have already been copied. The optional
  * callback code and user storage must remain live for the registration. */
}
OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* api,openrac_mod* mod){
 host=api;owner=mod;
 if(!mod||!has_public_field(20,offsetof(openrac_api,on_frame)+sizeof(api->on_frame))||
    !has_public_field(20,offsetof(openrac_api,setting_bool)+sizeof(api->setting_bool))||
    !has_public_field(20,offsetof(openrac_api,log)+sizeof(api->log))||
    !api->on_frame||!api->setting_bool||!api->log)return 1;
 /* Reserve callbacks during load, but register the ship only after the load
  * succeeded. The loader does not call unload for a failed load. */
 if(api->on_frame(mod,register_scout,NULL)!=OPENRAC_OK)return 1;
 if(has_public_field(42,offsetof(openrac_api,on_mods_loaded)+sizeof(api->on_mods_loaded))&&
    api->on_mods_loaded&&api->on_mods_loaded(mod,register_scout,NULL)!=OPENRAC_OK)return 1;
 return 0;
}
/* SDK1.42 unloads mods at process shutdown, after normal gameplay callbacks.
 * For a future hot-unload host, first unregister while grounded and defer
 * unloading callback code if the result is BUSY. Never free it during flight. */
OPENRAC_MOD_EXPORT void openrac_mod_unload(void){
 if(valid_ships(ships)&&scout)ships->unregister_ship(scout);
 scout=0;ships=NULL;
}
