// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "client_api.hpp"
#include "control_labels.hpp"
#include "hud_text.hpp"
#include <array>
#include <cstdint>

namespace spacevoyages {
// All optional public SDK calls live here. The legacy private interface has
// a different tail: never infer a public capability from its minor number.
template<class Function>
Function native_function(const openrac_api& api,const char* symbol,const char* signature="void()",const char* fallback=nullptr)noexcept {
#if OPENRAC_MOD_API_MINOR >= 21
    if(api.size>=offsetof(openrac_api,hook_entry)+sizeof api.hook_entry&&
       api.api_major==1&&api.api_minor>=21&&api.hook_entry)
        if(auto* entry=api.hook_entry(symbol,signature))return reinterpret_cast<Function>(entry);
#else
    (void)signature;
#endif
    return api.function?reinterpret_cast<Function>(api.function(fallback?fallback:symbol)):nullptr;
}

// Borrowed service metadata, independent of the SDK header used to build the mod.
// The provider owns the immutable table and id until program shutdown.
struct ModService {
    std::uint32_t version{},table_size{};
    const void* table{};
    const char* provider{};
    explicit operator bool()const noexcept{return table!=nullptr;}
};

class SdkServices final {
public:
    SdkServices(const openrac_api* api,openrac_mod* mod)noexcept:api_(api),mod_(mod){}
    HudLanguage language(HudLanguage fallback=HudLanguage::English)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 35
        if(has(35,offsetof(openrac_api,game_language)+sizeof api_->game_language)&&api_->game_language){
            std::array<char,3> code{};
            if(api_->game_language(code.data(),std::uint32_t(code.size()))==2&&code[2]==0){
                if(code[0]=='i'&&code[1]=='t')return HudLanguage::Italian;
                for(const char* known:{"en","fr","de","es","ja"})
                    if(code[0]==known[0]&&code[1]==known[1])return HudLanguage::English;
            }
        }
#endif
        return fallback;
    }
    bool game_data_supported()const noexcept {
#if OPENRAC_MOD_API_MINOR >= 33
        return has(33,offsetof(openrac_api,game_data_dir)+sizeof api_->game_data_dir)&&api_->game_data_dir;
#else
        return false;
#endif
    }
    // UTF-8, read-only game folder. Returns the official length/error code;
    // unavailable, refused, malformed or truncated paths always leave out empty.
    int game_data_dir(const char* game,char* out,std::uint32_t capacity)const noexcept {
        if(!out||!capacity)return OPENRAC_HOOK_UNKNOWN;
        out[0]=0;
#if OPENRAC_MOD_API_MINOR >= 33
        if(!game||!game[0]||!mod_||!game_data_supported())return OPENRAC_HOOK_UNKNOWN;
        const int length=api_->game_data_dir(mod_,game,out,capacity);
        if(length>0&&std::uint32_t(length)<capacity&&
           std::memchr(out,0,std::size_t(length)+1)==out+length)return length;
        out[0]=0;
        return length<=0?length:OPENRAC_HOOK_UNKNOWN;
#else
        (void)game;return OPENRAC_HOOK_UNKNOWN;
#endif
    }
    bool mod_services_supported()const noexcept {
#if OPENRAC_MOD_API_MINOR >= 42
        return mod_&&has(42,offsetof(openrac_api,service_find)+sizeof api_->service_find)&&
            api_->on_mods_loaded&&api_->service_provide&&api_->service_find;
#else
        return false;
#endif
    }
    // Register during openrac_mod_load. fn/user must remain valid until unload;
    // the callback discovers peers after every successful mod has loaded.
    int on_mods_loaded(openrac_frame_fn fn,void* user)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 42
        if(mod_services_supported()&&fn)return api_->on_mods_loaded(mod_,fn,user);
#else
        (void)fn;(void)user;
#endif
        return OPENRAC_HOOK_UNKNOWN;
    }
    // The host borrows this table without copying it: use immutable static
    // storage, with uint32_t size as its first member, for the mod's lifetime.
    int provide_service(const char* name,std::uint32_t version,const void* static_table,std::uint32_t table_size)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 42
        if(mod_services_supported()&&name&&name[0]&&version&&static_table&&table_size>=sizeof(std::uint32_t)){
            std::uint32_t declared{};std::memcpy(&declared,static_table,sizeof declared);
            if(declared>=sizeof declared&&declared<=table_size)
                return api_->service_provide(mod_,name,version,static_table,table_size);
        }
#else
        (void)name;(void)version;(void)static_table;(void)table_size;
#endif
        return OPENRAC_HOOK_UNKNOWN;
    }
    ModService find_service(const char* name,std::uint32_t min_version,std::uint32_t min_table_size=sizeof(std::uint32_t))const noexcept {
#if OPENRAC_MOD_API_MINOR >= 42
        if(mod_services_supported()&&name&&name[0]&&min_version&&min_table_size>=sizeof(std::uint32_t)){
            openrac_service found{};found.size=sizeof found;
            if(api_->service_find(mod_,name,min_version,&found)==OPENRAC_HOOK_OK&&found.size>=sizeof found&&
               found.version>=min_version&&found.table&&found.provider&&found.provider[0]&&found.table_size>=min_table_size){
                std::uint32_t declared{};std::memcpy(&declared,found.table,sizeof declared);
                if(declared>=min_table_size&&declared<=found.table_size)
                    return {found.version,declared,found.table,found.provider};
            }
        }
#else
        (void)name;(void)min_version;(void)min_table_size;
#endif
        return {};
    }
    ControlLabels control_labels()const noexcept {
        ControlLabels result;
#if OPENRAC_MOD_API_MINOR >= 31
        if(!has(31,offsetof(openrac_api,button_label)+sizeof api_->button_label)||!api_->button_label)return result;
        const auto label=[&](std::uint32_t button,auto& output){
            std::array<char,28> value{};
            const int device=api_->button_label(mod_,button,value.data(),std::uint32_t(value.size()));
            if(device<0||!value[0]||value.back()!=0)return;
            if(device==OPENRAC_BUTTONS_KEYS){
                output.fill(0);output[0]='[';
                std::size_t i=0;for(;i<value.size()-1&&value[i];++i)output[i+1]=value[i];
                output[i+1]=']';
            }else{
                output.fill(0);std::memcpy(output.data(),value.data(),value.size());
            }
        };
        label(OPENRAC_PAD_CROSS,result.cross);label(OPENRAC_PAD_CIRCLE,result.circle);
        label(OPENRAC_PAD_TRIANGLE,result.triangle);label(OPENRAC_PAD_SQUARE,result.square);
        label(OPENRAC_PAD_SELECT,result.select);label(OPENRAC_PAD_START,result.start);
#endif
        return result;
    }
    bool save_data_supported()const noexcept {
#if OPENRAC_MOD_API_MINOR >= 20
        return has(16,offsetof(openrac_api,on_save_data)+sizeof api_->on_save_data)&&
            api_->save_data_get&&api_->save_data_set&&api_->on_save_data;
#else
        return false;
#endif
    }
    int read_save(void* out,std::uint32_t capacity)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 20
        if(save_data_supported())return int(api_->save_data_get(mod_,out,capacity));
#else
        (void)out;(void)capacity;
#endif
        return -1;
    }
    bool write_save(const void* bytes,std::uint32_t size)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 20
        return save_data_supported()&&api_->save_data_set(mod_,bytes,size)==OPENRAC_HOOK_OK;
#else
        (void)bytes;(void)size;return false;
#endif
    }
    bool watch_save(openrac_frame_fn fn,void* user)const noexcept {
#if OPENRAC_MOD_API_MINOR >= 20
        return save_data_supported()&&api_->on_save_data(mod_,fn,user)==OPENRAC_HOOK_OK;
#else
        (void)fn;(void)user;return false;
#endif
    }
private:
    const openrac_api* api_{};openrac_mod* mod_{};
    bool has(unsigned minor,std::size_t bytes)const noexcept {
        return api_&&api_->size>=bytes&&api_->api_major==1&&api_->api_minor>=minor;
    }
};
}
