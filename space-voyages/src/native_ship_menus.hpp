// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "disc_binding.hpp"
#include "sdk_services.hpp"
#include <type_traits>
#include <openrac/openrac_mod.h>
#include <array>
#include <cstring>
#include <cstdio>

namespace spacevoyages {
// Runs the resident PAL ship menu (state 14) after transient_run yields.
// Only the menu branch of the native level loop is pumped. The level's
// simulation and transition dispatcher stay suspended throughout.
class NativeShipMenus {
public:
    explicit NativeShipMenus(const openrac_api& api) : api_(api) {
        if (!api.version || std::strcmp(api.version,disc::pal.version) ||
            !api.memory || !api.function || !api.relocate_data || !api.relocate_level_data) return;
        menu_=api.relocate_level_data(0,0x001ba070);
        mode_=api.relocate_level_data(0,0x0015f6a8);
        skip_=api.relocate_level_data(0,0x0015f6bc);
        frames_=api.relocate_level_data(0,0x0015f4f8);
        target_=api.relocate_level_data(0,0x00184514);
        pressed_=api.relocate_data(0x0013cc04);
        pause_root_=api.relocate_level_data(0,0x001b2908);
        enabled_panels_=api.relocate_level_data(0,0x001b2740);
        level_exit_=api.relocate_level_data(0,0x0015f650);
        messages_=api.relocate_data(0x0015f780);
        message_count_=api.relocate_data(0x001997fc);
        roll_=function<Step>("func_L00_001F70F0");
        send_=function<Step>("func_002349B8");
        swap_=function<Step>("func_00234948");
        small_=function<Step>("func_001FB598");
        aa_=function<Step>("func_001FB848");
        large_=function<Step>("func_001FB498");
        pad_=function<Step>("func_00218908");
        update_=function<Step>("func_L00_00277A88");
        draw_=function<Step>("func_L00_001F92C0");
        movie_=function<Step>("func_L00_0029AD18");
        sync_=function<void(*)(int)>("func_00234AC8");
        vsync_=function<int(*)(int)>("func_00122598");
        reset_=function<Step>("func_001F3D00");
        message_=native_function<int(*)(int)>(api_,"rac1.text.msg_string","i32(i32)","func_001FE540");
    }
    bool available() const noexcept {
        return valid(menu_,menu_bytes)&&valid(mode_)&&valid(skip_)&&valid(frames_)&&valid(target_)&&valid(pressed_)&&
            roll_&&send_&&swap_&&small_&&aa_&&large_&&pad_&&update_&&draw_&&sync_&&vsync_&&reset_;
    }
    int run_galaxy_map(int initial) const {
        if (!available() || initial<1 || initial>=19) return -1;
        const auto saved_mode=read(mode_), saved_skip=read(skip_), saved_target=read(target_);
        std::array<unsigned char,menu_bytes> saved_menu;
        std::memcpy(saved_menu.data(),api_.memory+menu_,saved_menu.size());
        const auto depart=message_entry(0x4f71), select=message_entry(select_caption);
        const bool rename=depart&&select&&valid(unsigned(read(select)));
        const auto saved_caption=rename?read(depart):0;
        if (rename) write(depart,read(select));
        write(mode_,3);
        write(menu_,14);
        write(menu_+0xc,0);
        write(menu_+0xf0,0); // No pending page from the previous boarding.
        write(target_,initial);
        int selected=-1;
        while (read(mode_)==3) {
            roll_();
            write(skip_,0);
            send_();swap_();small_();aa_();large_();
            pad_();
            const int pressed=read(pressed_);
            update_();
            // The retail close animation and resource cleanup have already
            // started. Convert its travel continuation to a plain close.
            if (read(menu_)==20) {
                const int action=read(menu_+0xc);
                if (action==2 && (pressed&0x40)) selected=read(target_);
                // The original Infobot button can replay a movie. Other
                // continuations would start gameplay or a planet transition.
                if (action>1 && (action!=3 || !movie_)) write(menu_+0xc,1);
            }
            if (!read(skip_) && read(mode_)==3) draw_();
            sync_(1);
            vsync_(0);
            write(frames_,read(frames_)+1);
            reset_();
        }
        if (rename) write(depart,saved_caption);
        if (read(mode_)==1 && movie_) movie_();
        std::memcpy(api_.memory+menu_,saved_menu.data(),saved_menu.size());
        write(target_,saved_target);
        write(mode_,saved_mode);
        write(skip_,saved_skip);
        return selected;
    }
    // The SDK uses the original Camera/Sound options widgets for this page.
    template<class OnFrame>
    bool run_ship_page(bool boarding,OnFrame on_frame) const {
        const auto options=options_page();
        if (!available() || !options || !message_ || !valid(level_exit_) || !valid(enabled_panels_,14*4)) return false;
        const auto saved_mode=read(mode_), saved_skip=read(skip_), saved_exit=read(level_exit_);
        std::array<unsigned char,menu_bytes> saved_menu;
        std::memcpy(saved_menu.data(),api_.memory+menu_,saved_menu.size());
        // In flight the native loop has already ended. Let the frontend
        // recognize a pause page while we pump only the menu branch.
        write(level_exit_,0);
        write(mode_,3);
        write(menu_,0);
        write(menu_+0xc,0);
        write(menu_+0xf0,options);
        write(menu_+0xf4,8);
        unsigned page=0;
        bool closing=false,shown=false;
        for (unsigned elapsed=0;read(mode_)==3;++elapsed) {
            begin_frame();
            const auto held=read(pressed_-4), pressed=read(pressed_);
            const bool active=page && read(menu_+4)==int(page) && !read(menu_+8);
            if (!active || boarding) {
                // The Options page is visited internally only. Never pass it
                // button presses while its widgets are setting up. Boarding
                // reads the two buttons directly, independent of list focus.
                for (const auto offset:{0x24u,0x20u,4u,0u}) write(pressed_-offset,0);
            }
            closing=closing || on_frame(active,held,pressed);
            update_();
            if (read(menu_)==20) {
                write(menu_+0xc,1);
            } else {
                const auto current=unsigned(read(menu_+4));
                if (!closing && !page && current==options) {
                    page=ship_page(options);
                    if (page) write(menu_+8,page);
                }
                if ((!page && elapsed>90) || (shown && !active)) closing=true;
                if (closing && current) write(menu_+0xc,1);
            }
            const bool visible=!closing && page && read(menu_+4)==int(page) && !read(menu_+8);
            shown=shown||visible;
            draw_ship_page(visible?page:0,boarding);
            finish_frame();
        }
        std::memcpy(api_.memory+menu_,saved_menu.data(),saved_menu.size());
        write(level_exit_,saved_exit);
        write(mode_,saved_mode);
        write(skip_,saved_skip);
        return shown;
    }
private:
    unsigned options_page() const {
        if (!valid(pause_root_,0x88)) return 0;
        for (unsigned slot=0x44;slot<0x7c;slot+=4) {
            const auto widget=unsigned(read(pause_root_+slot));
            if (!valid(widget,0x38)) continue;
            const auto item=unsigned(read(widget+0x34));
            if (!valid(item,8) || (unsigned(read(item))>>16)!=3) continue;
            const auto page=unsigned(read(item+4));
            if (valid(page,0x44) && read(page+0x3c)==8) return page;
        }
        return 0;
    }
    unsigned ship_page(unsigned options) const {
        const auto widget=unsigned(read(options+0x40));
        if (!valid(widget,0x38)) return 0;
        auto item=unsigned(read(widget+0x34));
        for (int i=0;i<16 && valid_menu_data(item,12);++i,item+=12) {
            const auto id=unsigned(read(item))&0xffff;
            if (!id) break;
            if (id<0x7d00 || id>=0x7d00+OPENRAC_UI_PAUSE_ITEMS_MAX) continue;
            // SDK text can live above 0x80000000 in guest statics. The native
            // function returns i32; its bits are an unsigned guest address.
            const auto label=static_cast<std::uint32_t>(message_(id));
            constexpr char name[]="Space Voyages";
            if (valid_menu_data(label,sizeof name) && !std::memcmp(api_.memory+label,name,sizeof name))
                return valid_menu_data(unsigned(read(item+4)),0x88) ? unsigned(read(item+4)) : 0;
        }
        return 0;
    }
    void begin_frame() const {
        roll_();
        write(skip_,0);
        send_();swap_();small_();aa_();large_();
        pad_();
    }
    void draw_ship_page(unsigned page,bool boarding) const {
        if (read(skip_) || read(mode_)!=3) return;
        if (page && !boarding) {
            // The cloned Camera page says Toggle. Use the game's own Cross
            // Select legend for a list of ships, for this draw only.
            const auto footer=unsigned(read(page+0x44+4*footer_slot));
            const auto rows=valid_menu_data(footer,0x38)?unsigned(read(footer+0x34)):0;
            if (valid_menu_data(rows,12)) {
                const auto item=read(rows);
                write(rows,(item&~0xffff)|select_caption);
                draw_();
                write(rows,item);
            } else {
                draw_();
            }
            return;
        }
        std::array<int,14> panels{};
        std::memcpy(panels.data(),api_.memory+enabled_panels_,sizeof panels);
        const auto footer=page+0x44+4*footer_slot;
        const auto original=page?read(footer):0;
        if (page) write(footer,read(page+0x40));
        for (unsigned i=0;i<panels.size();++i)
            if (!page || i!=footer_slot) write(enabled_panels_+4*i,0);
        draw_();
        if (page) write(footer,original);
        std::memcpy(api_.memory+enabled_panels_,panels.data(),sizeof panels);
    }
    void finish_frame() const {
        sync_(1);
        vsync_(0);
        write(frames_,read(frames_)+1);
        reset_();
    }
    using Step=void(*)();
    static constexpr unsigned menu_bytes=0x160;
    static constexpr unsigned footer_slot=4; // inherited Camera page footer
    static constexpr int select_caption=0x4f05;
    static bool valid(unsigned address,unsigned bytes=4) noexcept {
        return address>=0x10000 && address<=0x2000000-bytes;
    }
    static bool valid_menu_data(unsigned address,unsigned bytes) noexcept {
        // The SDK clones pause pages into OpenRAC's guest statics.
        return valid(address,bytes) || (address>=0xe0200000 && address<=0xe0300000-bytes);
    }
    template<class T> T function(const char* name) const {
        const char* signature="void()";
        if constexpr(std::is_same_v<T,int(*)(int)>)signature="i32(i32)";
        if constexpr(std::is_same_v<T,unsigned(*)(int)>)signature="u32(i32)";
        if constexpr(std::is_same_v<T,void(*)(int)>)signature="void(i32)";
        return native_function<T>(api_,name,signature);
    }
    int read(unsigned address) const noexcept {
        int value;
        std::memcpy(&value,api_.memory+address,sizeof value);
        return value;
    }
    void write(unsigned address,int value) const noexcept {
        std::memcpy(api_.memory+address,&value,sizeof value);
    }
    unsigned message_entry(int id) const noexcept {
        if (!valid(messages_) || !valid(message_count_)) return 0;
        const auto table=unsigned(read(messages_));
        const auto count=read(message_count_);
        if (count<1 || count>4096 || !valid(table,unsigned(count)*16)) return 0;
        for (int i=0;i<count;++i) {
            const auto entry=table+unsigned(i)*16;
            if (read(entry+4)==id) return entry;
        }
        return 0;
    }
    const openrac_api& api_;
    unsigned menu_{},mode_{},skip_{},frames_{},target_{},pressed_{};
    unsigned messages_{},message_count_{},pause_root_{},enabled_panels_{},level_exit_{};
    int(*message_)(int){};
    Step roll_{},send_{},swap_{},small_{},aa_{},large_{},pad_{},update_{},draw_{},reset_{},movie_{};
    void(*sync_)(int){};
    int(*vsync_)(int){};
};
}
