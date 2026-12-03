// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_ship_menus.hpp"
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/mman.h>
#endif

namespace {
void check(bool value){if(!value)std::abort();}
constexpr std::uint32_t mode=0x15f6a8,menu=0x1ba070,options=0x172000;
constexpr std::uint32_t custom_page=0xe0200200,custom_label=0xe0200100;
unsigned char* memory{};
unsigned updates{},draws{},active_frames{},hook_calls{};
void write(std::uint32_t address,std::uint32_t value){std::memcpy(memory+address,&value,4);}
std::uint32_t read(std::uint32_t address){std::uint32_t value{};std::memcpy(&value,memory+address,4);return value;}
void nothing(){}
void sync(int){}
int vsync(int){return 0;}
int message(int id){check(id==0x7d00);return static_cast<int>(custom_label);}
void update(){
    check(++updates<8);
    if(read(menu+0xc)==1){write(mode,6);return;}
    if(read(menu+8)){write(menu+4,read(menu+8));write(menu+8,0);}
    else if(!read(menu+4))write(menu+4,options);
}
void draw(){++draws;}
void* function(const char* name){
    if(!std::strcmp(name,"func_L00_00277A88"))return reinterpret_cast<void*>(&update);
    if(!std::strcmp(name,"func_L00_001F92C0"))return reinterpret_cast<void*>(&draw);
    if(!std::strcmp(name,"func_00234AC8"))return reinterpret_cast<void*>(&sync);
    if(!std::strcmp(name,"func_00122598"))return reinterpret_cast<void*>(&vsync);
    if(!std::strcmp(name,"func_001FE540"))return reinterpret_cast<void*>(&message);
    return reinterpret_cast<void*>(&nothing);
}
#if OPENRAC_MOD_API_MINOR >= 21
void* entry(const char* name,const char* signature){
    if(std::strcmp(name,"rac1.text.msg_string"))return nullptr;
    check(!std::strcmp(signature,"i32(i32)"));++hook_calls;
    return reinterpret_cast<void*>(&message);
}
#endif
struct GuestMemory {
    static constexpr std::size_t size=std::size_t(1)<<32;
    GuestMemory(){
#ifdef _WIN32
        memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,size,MEM_RESERVE,PAGE_NOACCESS));check(memory);
        check(VirtualAlloc(memory,0x2000000,MEM_COMMIT,PAGE_READWRITE)!=nullptr);
        check(VirtualAlloc(memory+0xe0200000,0x100000,MEM_COMMIT,PAGE_READWRITE)!=nullptr);
#else
        memory=static_cast<unsigned char*>(mmap(nullptr,size,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));check(memory!=MAP_FAILED);
        check(mprotect(memory,0x2000000,PROT_READ|PROT_WRITE)==0);
        check(mprotect(memory+0xe0200000,0x100000,PROT_READ|PROT_WRITE)==0);
#endif
    }
    ~GuestMemory(){
#ifdef _WIN32
        VirtualFree(memory,0,MEM_RELEASE);
#else
        munmap(memory,size);
#endif
    }
};
void run(bool hooks){
    updates=draws=active_frames=hook_calls=0;
    write(mode,6);write(menu,14);write(menu+4,0);write(menu+8,0);write(menu+0xc,0);
    write(0x1b2908+0x44,0x170000);write(0x170000+0x34,0x171000);
    write(0x171000,3u<<16);write(0x171004,options);write(options+0x3c,8);
    write(options+0x40,0x173000);write(0x173000+0x34,0x174000);
    write(0x174000,0x7d00);write(0x174004,custom_page);write(0x17400c,0);
    std::memcpy(memory+custom_label,"Space Voyages",14);
    openrac_api api{};api.size=sizeof api;api.api_major=1;api.api_minor=OPENRAC_MOD_API_MINOR;
    api.version="pal";api.memory=memory;api.function=function;
    api.relocate_data=+[](std::uint32_t at){return at;};
    api.relocate_level_data=+[](int,std::uint32_t at){return at;};
#if OPENRAC_MOD_API_MINOR >= 21
    if(hooks)api.hook_entry=entry;
#else
    (void)hooks;
#endif
    const spacevoyages::NativeShipMenus native(api);check(native.available());
    check(native.run_ship_page(false,+[](bool active,int,int){return active&&++active_frames==2;}));
    check(active_frames==2&&draws>=2&&read(mode)==6&&read(menu)==14);
#if OPENRAC_MOD_API_MINOR >= 21
    check(hook_calls==unsigned(hooks));
#endif
}
}
int main(){
    GuestMemory guest;run(false);run(true);
    std::puts("PASS: native pause-page discovery, display and restore with SDK text and pages above 0x80000000, through both hook entry and legacy lookup");
}
