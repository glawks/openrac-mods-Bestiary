// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openrac/openrac_mod.h>
#include "disc_binding.hpp"
#include <array>
#include <cstdint>

namespace spacevoyages {
struct OfficialLoopSource {
    void* user{};
    int (*tick)(void*,float,std::uint16_t,const std::uint8_t*){};
    void (*draw)(void*,int,int){};
    void (*closing)(void*){};
};
// PAL's resident native frame loop, owned synchronously by the public
// Ship_TravelTo hook. No host extension, private hook or foreign event loop.
class OfficialTravel final {
public:
    using NativeTravel=void(*)(int);
    enum class State {Idle,Takeoff,Held,Returning,Committed,Finished,Failed};
    OfficialTravel(const openrac_api*,openrac_mod*,const disc::Binding&)noexcept;
    bool bind()noexcept; // resolve current resident program after a level exists
    bool available()const noexcept;
    // Caller has already checked ordinary-departure eligibility and keeps its
    // departure autosave guard active around this call. carrier is 531..533.
    bool begin(NativeTravel original,int provisional_destination,int carrier);
    bool prepare(NativeTravel original,int provisional_destination,int carrier){return begin(original,provisional_destination,carrier);}
    void capture_pad(int port,const std::uint8_t* report,std::uint32_t size)noexcept;
    void pump_begin();
    void update_takeoff();
    void draw_origin(); // draw only: never advance hero, mobys or game physics
    void pump_end();
    bool takeoff_finished()const noexcept;
    bool hold_world()noexcept;
    int run_free_flight(const OfficialLoopSource&);
    // Return true only after a validated native continuation was installed.
    // commit does not call DoSpaceTransition: return from the outer hook does.
    bool commit(int campaign_destination,int carrier)noexcept;
    bool cancel(); // native same-origin landing, then pump until returning_finished
    bool returning_finished()noexcept;
    void on_init_transition(int mode,NativeTravel original);
    void observe()noexcept;
    State state()const noexcept{return state_;}
    int origin()const noexcept{return origin_;}
    int destination()const noexcept{return destination_;}
    int carrier()const noexcept{return carrier_;}
    unsigned pumped_frames()const noexcept{return pumped_frames_;}
private:
    using Step=void(*)();using IntegerStep=int(*)();using Sync=void(*)(int);using VSync=int(*)(int);
    const openrac_api* api_{};openrac_mod* mod_{};const disc::Binding& binding_;
    NativeTravel original_{};State state_=State::Idle;
    int origin_=-1,destination_=-1,carrier_=531,saved_pending_=-1;
    unsigned pumped_frames_{};bool in_frame_{},audio_updated_{},origin_drawn_{};
    float saved_fade_{},saved_white_fade_{};
    std::uint16_t held_{};std::array<std::uint8_t,4> analog_{{128,128,128,128}};
    std::uint32_t mode_{},mode_frames_{},exit_{},skip_{},frames_{},pending_{},shared_{},menu_{},fade_{},white_fade_{},clock_paused_{};
    Step roll_{},send_{},swap_{},init_chain_{},small_{},aa_{},large_{},pad_{},update_{},dispatch_{},draw_{},reset_{},card_{},menu_tick_{},clock_{},flush_{};
    IntegerStep audio_{},sound_flush_{};Sync sync_{};VSync vsync_{};
    template<class T>T read(std::uint32_t)const noexcept;
    template<class T>bool write(std::uint32_t,T)noexcept;
    bool current_origin()const noexcept;
    bool frame_origin()noexcept;
    void restore_fade()noexcept;
};
}
