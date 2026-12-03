// SPDX-License-Identifier: GPL-3.0-or-later
#include "client_api.hpp"
#include <cstdio>
#include <cstdlib>
#if OPENRAC_MOD_API_MINOR >= 20
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif
using namespace spacevoyages;
namespace {
void check(bool value){if(!value)std::abort();}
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
};
}
int main(){
    openrac_api core{};core.size=sizeof core;core.api_major=1;core.api_minor=20;
    space_voyages_bridge_v1 bridge{};bridge.size=sizeof bridge;bridge.abi=SPACE_VOYAGES_BRIDGE_ABI;
    check(public_core_compatible(&core)&&!public_core_compatible(nullptr));
    const ClientApi full(core,bridge);check(full.size==core.size&&full.bridge_size==bridge.size&&!has_scene_transport(&full));
    for(int scenario=0;scenario<4;++scenario){auto invalid=bridge;
        if(scenario==0)invalid.abi=2;else invalid.size=static_cast<std::uint32_t>(scenario==1?0:scenario==2?4:sizeof bridge-1);
        bool refused=false;try{const ClientApi bad(core,invalid);}catch(const std::runtime_error&){refused=true;}check(refused);
    }
    Guarded guard;
#if OPENRAC_MOD_API_MINOR >= 21
    constexpr auto public20_bytes=offsetof(openrac_api,hook_entry);
#else
    constexpr auto public20_bytes=sizeof(openrac_api);
#endif
    check(public20_bytes<guard.page);
    auto* short_core=reinterpret_cast<openrac_api*>(guard.data+guard.page-public20_bytes);
    std::memcpy(short_core,&core,public20_bytes);short_core->size=public20_bytes;
    const ClientApi extended(*short_core,bridge);check(extended.size==public20_bytes&&extended.api_minor==20);
#if OPENRAC_MOD_API_MINOR >= 21
    check(!extended.hook_entry);
#endif
#if OPENRAC_MOD_API_MINOR >= 31
    check(!extended.button_label&&!extended.on_overlay_phases);
#endif
    auto* short_bridge=reinterpret_cast<space_voyages_bridge_v1*>(guard.data+guard.page-4);
    short_bridge->size=4;bool refused=false;
    try{const ClientApi bad(core,*short_bridge);}catch(const std::runtime_error&){refused=true;}check(refused);
    std::puts("PASS: unchanged public prefix, real guard-page SDK1.20 input, zero-filled newer capabilities, short/private ABI refusal before pointer reads");
}
#else
namespace {void present(){};}
int main(){
    spacevoyages::ClientApi api{};api.size=sizeof api;api.api_major=1;api.api_minor=17;
#define PRESENT(name) api.name=reinterpret_cast<decltype(api.name)>(&present)
    PRESENT(transient_run);PRESENT(transient_gl_proc);PRESENT(transient_audio_create);
    PRESENT(transient_audio_release);PRESENT(transient_audio_play);PRESENT(transient_audio_set);
    PRESENT(transient_audio_stop);PRESENT(transient_audio_pause);PRESENT(transient_audio_playing);PRESENT(transient_audio_stats);
#undef PRESENT
    if(!spacevoyages::has_scene_transport(&api))return 1;
    for(const auto minor:{16,18,20,31}){api.api_minor=minor;if(spacevoyages::has_scene_transport(&api))return 1;}
    std::puts("PASS: legacy private ABI17 refuses older and public runtimes before reading its incompatible tail");
}
#endif
