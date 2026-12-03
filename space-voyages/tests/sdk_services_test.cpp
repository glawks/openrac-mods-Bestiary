// SPDX-License-Identifier: GPL-3.0-or-later
#include "sdk_services.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if OPENRAC_MOD_API_MINOR >= 33
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif
#endif
using namespace spacevoyages;
namespace {
unsigned legacy_calls{},entry_calls{},label_calls{},read_calls{},write_calls{},watch_calls{};
void old_function(){} void hooked_function(){}
#define check(value) do{if(!(value)){std::fprintf(stderr,"FAIL sdk_services_test.cpp:%d: %s\n",__LINE__,#value);std::abort();}}while(false)
const char* fallback_name="rac1.ship.travel_to";
void* legacy(const char* name){++legacy_calls;check(std::strcmp(name,fallback_name)==0);return reinterpret_cast<void*>(&old_function);}
#if OPENRAC_MOD_API_MINOR >= 31
bool entry_missing{};int device=OPENRAC_BUTTONS_KEYS;
void* entry(const char* name,const char* signature){
    ++entry_calls;check(std::strcmp(name,"rac1.ship.travel_to")==0);check(std::strcmp(signature,"void(i32)")==0);
    return entry_missing?nullptr:reinterpret_cast<void*>(&hooked_function);
}
int label(openrac_mod*,std::uint32_t,char* out,std::uint32_t size){++label_calls;std::strncpy(out,device==OPENRAC_BUTTONS_KEYS?"SPACE":"A",size);return device;}
std::uint32_t get(openrac_mod*,void*,std::uint32_t){++read_calls;return 12;}
int set(openrac_mod*,const void*,std::uint32_t){++write_calls;return OPENRAC_HOOK_OK;}
int watch(openrac_mod*,openrac_frame_fn,void*){++watch_calls;return OPENRAC_HOOK_OK;}
#endif
#if OPENRAC_MOD_API_MINOR >= 33
unsigned path_calls{};int path_mode{};
int game_path(openrac_mod* mod,const char* game,char* out,std::uint32_t capacity){
    ++path_calls;check(mod&&std::strcmp(game,"rac1")==0);
    if(path_mode==1){std::memset(out,'x',capacity);return int(capacity);}
    if(path_mode==2){std::memcpy(out,"x\0x",3);return 3;}
    if(path_mode==3){std::strcpy(out,"partial");return OPENRAC_HOOK_REFUSED;}
    if(path_mode==4)return 0;
    const char* path="C:/Giochi/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E/rac1/data";
    const auto length=std::strlen(path);check(length<capacity);std::memcpy(out,path,length+1);return int(length);
}
struct Guarded {
    std::size_t page{};unsigned char* data{};
    Guarded(){
#ifdef _WIN32
        SYSTEM_INFO info{};GetSystemInfo(&info);page=info.dwPageSize;
        data=static_cast<unsigned char*>(VirtualAlloc(nullptr,page*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));check(data);
        DWORD old{};check(VirtualProtect(data+page,page,PAGE_NOACCESS,&old)!=0);
#else
        page=std::size_t(sysconf(_SC_PAGESIZE));
        data=static_cast<unsigned char*>(mmap(nullptr,page*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
        check(data!=MAP_FAILED&&mprotect(data+page,page,PROT_NONE)==0);
#endif
    }
    ~Guarded(){
#ifdef _WIN32
        VirtualFree(data,0,MEM_RELEASE);
#else
        munmap(data,page*2);
#endif
    }
    const openrac_api* prefix(const openrac_api& source,std::size_t bytes){
        check(bytes<page);auto* api=reinterpret_cast<openrac_api*>(data+page-bytes);
        std::memcpy(api,&source,bytes);api->size=std::uint32_t(bytes);return api;
    }
};
void game_data_tests(openrac_api api,openrac_mod* mod){
    api.size=sizeof api;api.api_major=1;api.api_minor=OPENRAC_MOD_API_MINOR;api.game_data_dir=game_path;
    SdkServices sdk(&api,mod);std::array<char,128> path{};
    check(sdk.game_data_supported());check(sdk.game_data_dir("rac1",path.data(),std::uint32_t(path.size()))>0);
    check(std::strcmp(path.data(),"C:/Giochi/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E/rac1/data")==0&&path_calls==1);
    for(path_mode=1;path_mode<=4;++path_mode){
        path.fill('z');const int result=sdk.game_data_dir("rac1",path.data(),std::uint32_t(path.size()));
        check(path[0]==0);check(result==(path_mode==3?OPENRAC_HOOK_REFUSED:path_mode==4?0:OPENRAC_HOOK_UNKNOWN));
    }
    path_mode=0;const auto calls=path_calls;
    check(sdk.game_data_dir(nullptr,path.data(),std::uint32_t(path.size()))==OPENRAC_HOOK_UNKNOWN);
    check(sdk.game_data_dir("rac1",nullptr,0)==OPENRAC_HOOK_UNKNOWN&&path_calls==calls);
    check(SdkServices(&api,nullptr).game_data_dir("rac1",path.data(),128)==OPENRAC_HOOK_UNKNOWN);
    for(const int scenario:{0,1,2}){
        auto short_api=api;if(scenario==0)short_api.api_major=2;else if(scenario==1)short_api.api_minor=32;else short_api.game_data_dir=nullptr;
        SdkServices unsupported(&short_api,mod);path[0]='x';check(!unsupported.game_data_supported());
        check(unsupported.game_data_dir("rac1",path.data(),128)==OPENRAC_HOOK_UNKNOWN&&path[0]==0&&path_calls==calls);
    }
    for(const auto minor:{20,31}){auto older=api;older.api_minor=minor;SdkServices old_sdk(&older,mod);
        check(!old_sdk.game_data_supported());check(old_sdk.game_data_dir("rac1",path.data(),128)==OPENRAC_HOOK_UNKNOWN&&path_calls==calls);}
    Guarded guard;SdkServices truncated(guard.prefix(api,offsetof(openrac_api,game_data_dir)),mod);
    check(!truncated.game_data_supported());check(truncated.game_data_dir("rac1",path.data(),128)==OPENRAC_HOOK_UNKNOWN&&path[0]==0);
}
#endif
#if OPENRAC_MOD_API_MINOR >= 35
unsigned language_calls{};const char* language_code="it";int language_length=2;
int game_language(char* out,std::uint32_t capacity){
    ++language_calls;check(capacity==3);std::memcpy(out,language_code,3);return language_length;
}
void language_tests(openrac_api api,openrac_mod* mod){
    api.size=sizeof api;api.api_major=1;api.api_minor=OPENRAC_MOD_API_MINOR;api.game_language=game_language;
    SdkServices sdk(&api,mod);check(sdk.language()==HudLanguage::Italian);
    for(const char* code:{"en","fr","de","es","ja"}){language_code=code;check(sdk.language(HudLanguage::Italian)==HudLanguage::English);}
    for(const char* code:{"IT","xx","itX"}){language_code=code;check(sdk.language()==HudLanguage::English);}
    language_code="it";language_length=1;check(sdk.language()==HudLanguage::English);language_length=2;
    const auto calls=language_calls;
    for(const int scenario:{0,1,2}){
        auto short_api=api;if(scenario==0)short_api.api_major=2;else if(scenario==1)short_api.api_minor=34;else short_api.game_language=nullptr;
        check(SdkServices(&short_api,mod).language(HudLanguage::Italian)==HudLanguage::Italian&&language_calls==calls);
    }
    for(const auto minor:{20,31}){auto older=api;older.api_minor=minor;
        check(SdkServices(&older,mod).language(HudLanguage::Italian)==HudLanguage::Italian&&language_calls==calls);}
    Guarded guard;SdkServices truncated(guard.prefix(api,offsetof(openrac_api,game_language)),mod);
    check(truncated.language(HudLanguage::Italian)==HudLanguage::Italian&&language_calls==calls);
}
#endif
#if OPENRAC_MOD_API_MINOR >= 42
struct ProviderTable {std::uint32_t size;int(*increment)(int);};
int increment(int value){return value+1;}
const ProviderTable provider_table{sizeof(ProviderTable),increment};
const void* provided{};std::uint32_t provided_size{},provided_version{};
bool loading=true;unsigned provide_calls{},find_calls{},loaded_calls{};int service_mode{};
openrac_frame_fn loaded_callback{};void* loaded_user{};
int provide(openrac_mod* mod,const char* name,std::uint32_t version,const void* table,std::uint32_t size){
    ++provide_calls;check(mod&&std::strcmp(name,"space-voyages/test")==0);
    if(!loading)return OPENRAC_E_TOO_LATE;if(provided)return OPENRAC_E_TAKEN;
    provided=table;provided_size=size;provided_version=version;return OPENRAC_OK;
}
int find(openrac_mod* mod,const char* name,std::uint32_t min_version,openrac_service* out){
    ++find_calls;check(mod&&std::strcmp(name,"space-voyages/test")==0&&out&&out->size==sizeof *out);
    if(!provided)return OPENRAC_E_UNKNOWN;
    out->version=provided_version;out->provider="space-voyages";
    if(provided_version<min_version)return OPENRAC_E_SIGNATURE;
    out->table=provided;out->table_size=provided_size;
    if(service_mode==1)return OPENRAC_E_UNKNOWN;
    if(service_mode==2)out->version=0;
    if(service_mode==3)out->table_size=3;
    if(service_mode==4)out->size=4;
    if(service_mode==5)out->table=nullptr;
    if(service_mode==6)out->table_size=sizeof(std::uint32_t);
    if(service_mode==7)out->provider=nullptr;
    if(service_mode==8)out->provider="";
    static const ProviderTable oversized{sizeof(ProviderTable)+1,increment},empty{0,increment};
    if(service_mode==9)out->table=&oversized;
    if(service_mode==10)out->table=&empty;
    return OPENRAC_OK;
}
int mods_loaded(openrac_mod* mod,openrac_frame_fn fn,void* user){
    ++loaded_calls;check(mod&&fn);
    if(!loading)return OPENRAC_E_TOO_LATE;
    loaded_callback=fn;loaded_user=user;return OPENRAC_OK;
}
struct Discovery {const openrac_api* api;openrac_mod* mod;ModService service;unsigned calls{};};
void discover(void* user){
    auto& state=*static_cast<Discovery*>(user);++state.calls;
    state.service=SdkServices(state.api,state.mod).find_service("space-voyages/test",2,sizeof(ProviderTable));
}
void service_tests(openrac_api api,openrac_mod* mod){
    api.size=sizeof api;api.api_major=1;api.api_minor=OPENRAC_MOD_API_MINOR;
    api.service_provide=provide;api.service_find=find;api.on_mods_loaded=mods_loaded;
    Discovery state{&api,mod,{},0};
    {
        SdkServices temporary(&api,mod);check(temporary.mod_services_supported());
        check(!temporary.find_service("space-voyages/test",2,sizeof(ProviderTable)));
        check(temporary.on_mods_loaded(discover,&state)==OPENRAC_OK);
        check(temporary.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_OK);
    }
    // Both callback context and immutable provider storage outlive the facade;
    // lookup observes registrations made after the consumer's load.
    loading=false;loaded_callback(loaded_user);check(state.calls==1&&state.service);
    check(state.service.table==&provider_table&&state.service.version==2&&state.service.table_size==sizeof provider_table);
    check(std::strcmp(state.service.provider,"space-voyages")==0);
    check(static_cast<const ProviderTable*>(state.service.table)->increment(41)==42);
    SdkServices sdk(&api,mod);
    check(sdk.on_mods_loaded(discover,&state)==OPENRAC_E_TOO_LATE);
    check(sdk.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_E_TOO_LATE);
    loading=true;check(sdk.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_E_TAKEN);
    check(provided==&provider_table);check(!sdk.find_service("space-voyages/test",3));
    for(service_mode=1;service_mode<=10;++service_mode)check(!sdk.find_service("space-voyages/test",2,sizeof(ProviderTable)));
    service_mode=0;check(!sdk.find_service("space-voyages/test",2,sizeof(ProviderTable)+1));
    const auto finds=find_calls,provides=provide_calls,callbacks=loaded_calls;
    check(!sdk.find_service(nullptr,1));check(!sdk.find_service("space-voyages/test",0));
    check(sdk.on_mods_loaded(nullptr,&state)==OPENRAC_HOOK_UNKNOWN);
    check(sdk.provide_service("space-voyages/test",0,&provider_table,sizeof provider_table)==OPENRAC_HOOK_UNKNOWN);
    const ProviderTable malformed{sizeof(ProviderTable)+1,increment};
    check(sdk.provide_service("space-voyages/test",1,&malformed,sizeof malformed)==OPENRAC_HOOK_UNKNOWN);
    for(const int scenario:{0,1,2,3,4}){
        auto short_api=api;if(scenario==0)short_api.api_major=2;else if(scenario==1)short_api.api_minor=41;
        else if(scenario==2)short_api.on_mods_loaded=nullptr;else if(scenario==3)short_api.service_provide=nullptr;else short_api.service_find=nullptr;
        SdkServices unsupported(&short_api,mod);check(!unsupported.mod_services_supported());
        check(!unsupported.find_service("space-voyages/test",1));check(unsupported.on_mods_loaded(discover,&state)==OPENRAC_HOOK_UNKNOWN);
        check(unsupported.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_HOOK_UNKNOWN);
    }
    for(const auto minor:{20,31}){auto older=api;older.api_minor=minor;SdkServices old_sdk(&older,mod);
        check(!old_sdk.mod_services_supported()&&!old_sdk.find_service("space-voyages/test",1));
        check(old_sdk.on_mods_loaded(discover,&state)==OPENRAC_HOOK_UNKNOWN);
        check(old_sdk.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_HOOK_UNKNOWN);}
    Guarded guard;
    for(const auto bytes:{offsetof(openrac_api,on_mods_loaded),offsetof(openrac_api,service_provide),offsetof(openrac_api,service_find)}){
        SdkServices truncated(guard.prefix(api,bytes),mod);check(!truncated.mod_services_supported());
        check(!truncated.find_service("space-voyages/test",1));check(truncated.on_mods_loaded(discover,&state)==OPENRAC_HOOK_UNKNOWN);
        check(truncated.provide_service("space-voyages/test",2,&provider_table,sizeof provider_table)==OPENRAC_HOOK_UNKNOWN);
    }
    check(find_calls==finds&&provide_calls==provides&&loaded_calls==callbacks);
}
#endif
}
int main(){
    openrac_api api{};api.size=sizeof api;api.api_major=1;api.api_minor=OPENRAC_MOD_API_MINOR;api.function=legacy;
    auto* mod=reinterpret_cast<openrac_mod*>(std::uintptr_t(1));
    SdkServices sdk(&api,mod);check(!sdk.save_data_supported());check(sdk.read_save(nullptr,0)==-1);
    check(!sdk.write_save(nullptr,0));check(!sdk.watch_save(nullptr,nullptr));
    check(sdk.control_labels().triangle[0]==0x12);
    check(native_function<void(*)()>(api,"rac1.ship.travel_to","void(i32)")==old_function&&legacy_calls==1);
#if OPENRAC_MOD_API_MINOR >= 31
    api.hook_entry=entry;api.button_label=label;api.save_data_get=get;api.save_data_set=set;api.on_save_data=watch;
    check(native_function<void(*)()>(api,"rac1.ship.travel_to","void(i32)")==hooked_function&&entry_calls==1&&legacy_calls==1);
    entry_missing=true;check(native_function<void(*)()>(api,"rac1.ship.travel_to","void(i32)")==old_function&&legacy_calls==2);
    fallback_name="func_test";
    check(native_function<void(*)()>(api,"rac1.ship.travel_to","void(i32)",fallback_name)==old_function&&legacy_calls==3);
    check(std::strcmp(sdk.control_labels().cross.data(),"[SPACE]")==0&&label_calls==6);
    device=OPENRAC_BUTTONS_LETTERS;check(std::strcmp(sdk.control_labels().cross.data(),"A")==0);
    check(sdk.save_data_supported()&&sdk.read_save(nullptr,0)==12&&sdk.write_save(nullptr,0)&&sdk.watch_save(nullptr,nullptr));
    check(read_calls==1&&write_calls==1&&watch_calls==1);
    api.size=offsetof(openrac_api,on_save_data);check(!sdk.save_data_supported());
    check(sdk.control_labels().triangle[0]==0x12); // Short ABI tables never read their tail.
    api.size=sizeof api;api.api_minor=15;check(!sdk.save_data_supported());
    const auto count=label_calls;check(sdk.control_labels().triangle[0]==0x12&&label_calls==count);
    api.api_major=2;check(!sdk.save_data_supported());
#endif
    SdkServices absent(nullptr,nullptr);check(!absent.save_data_supported());check(absent.control_labels().triangle[0]==0x12);
    check(absent.language(HudLanguage::Italian)==HudLanguage::Italian);
    char path[16]="stale";check(absent.game_data_dir("rac1",path,sizeof path)==OPENRAC_HOOK_UNKNOWN&&path[0]==0);
    check(!absent.game_data_supported()&&!absent.mod_services_supported()&&!absent.find_service("space-voyages/test",1));
    check(absent.on_mods_loaded(nullptr,nullptr)==OPENRAC_HOOK_UNKNOWN);
    check(absent.provide_service("space-voyages/test",1,nullptr,0)==OPENRAC_HOOK_UNKNOWN);
#if OPENRAC_MOD_API_MINOR >= 33
    game_data_tests(api,mod);
#endif
#if OPENRAC_MOD_API_MINOR >= 35
    language_tests(api,mod);
#endif
#if OPENRAC_MOD_API_MINOR >= 42
    service_tests(api,mod);
#endif
    std::puts("PASS: guarded optional SDK capabilities, language/path fallback, static service lifetime, load-phase registration, live labels, saves and hook-chain resolution");
}
