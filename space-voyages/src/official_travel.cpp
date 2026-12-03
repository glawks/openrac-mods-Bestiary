// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_travel.hpp"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace spacevoyages {
namespace {
bool address_valid(std::uint32_t at,std::size_t size){return at>=0x10000&&at<=0x2000000-size;}
bool carrier_valid(int carrier){return carrier>=531&&carrier<=533;}
bool destination_valid(int level){return level>=1&&level<=18;}
}
OfficialTravel::OfficialTravel(const openrac_api* api,openrac_mod* mod,const disc::Binding& binding)noexcept
    :api_(api),mod_(mod),binding_(binding){}
template<class T>T OfficialTravel::read(std::uint32_t at)const noexcept{
    T value{};if(api_&&api_->memory&&address_valid(at,sizeof value))std::memcpy(&value,api_->memory+at,sizeof value);return value;
}
template<class T>bool OfficialTravel::write(std::uint32_t at,T value)noexcept{
    if(!api_||!api_->memory||!address_valid(at,sizeof value))return false;
    std::memcpy(api_->memory+at,&value,sizeof value);return true;
}
bool OfficialTravel::bind()noexcept{
    // The following symbols/addresses are the PAL resident sources in
    // ship_mode_and_level_entry.c, level_runtime_and_menus.c and space.c.
    // Resolve only after a resident level is loaded, never from mod_load.
    if(!api_||api_->size<offsetof(openrac_api,loaded_level)+sizeof api_->loaded_level||
       api_->api_major!=1||api_->api_minor<20||!api_->memory||!api_->function||
       !api_->relocate_data||!api_->relocate_level_data||!api_->loaded_level||
       !api_->game||!api_->version||std::strcmp(api_->game,"rac1")||std::strcmp(api_->version,"pal")||
       std::strcmp(binding_.version,"pal")||!destination_valid(api_->loaded_level()))return false;
    mode_=api_->relocate_level_data(0,0x0015f6a8);exit_=api_->relocate_level_data(0,0x0015f650);
    skip_=api_->relocate_level_data(0,0x0015f6bc);frames_=api_->relocate_level_data(0,0x0015f4f8);
    mode_frames_=api_->relocate_level_data(0,0x0015f6ac);
    fade_=api_->relocate_level_data(0,0x0015f4fc);white_fade_=api_->relocate_level_data(0,0x0015f500);
    clock_paused_=api_->relocate_level_data(0,0x0015f690);
    pending_=disc::resolve(binding_.pending_destination,api_->relocate_data,api_->relocate_level_data);
    shared_=disc::resolve(binding_.shared_ship,api_->relocate_data,api_->relocate_level_data);
    menu_=disc::resolve(binding_.menu,api_->relocate_data,api_->relocate_level_data);
#define STEP(member,name) do {member=reinterpret_cast<decltype(member)>(api_->function(name));if(!member&&api_->log)api_->log(mod_,OPENRAC_LOG_ERROR,"Native travel missing public function: " name);}while(false)
    STEP(roll_,"func_L00_001F70F0");STEP(send_,"func_002349B8");STEP(swap_,"func_00234948");
    STEP(init_chain_,"func_002348E8");
    STEP(small_,"func_001FB598");STEP(aa_,"func_001FB848");STEP(large_,"func_001FB498");
    // UpdatePadL00 is a duplicate of the resident UpdatePad; only the
    // resident name is present in the stock public function catalogue.
    STEP(pad_,"func_00218908");STEP(update_,"func_00230A90");STEP(dispatch_,"func_00232200");
    STEP(draw_,"func_L00_001F91B0");STEP(reset_,"func_001F3D00");STEP(card_,"func_00209E68");
    STEP(menu_tick_,"func_00209070");STEP(clock_,"func_00228110");STEP(flush_,"func_L00_001F3A78");
    STEP(audio_,"func_0022DD68");STEP(sound_flush_,"func_0012DDC0");
    STEP(sync_,"func_00234AC8");STEP(vsync_,"func_00122598");
#undef STEP
    const bool ready=available();
    if(!ready&&api_->log)api_->log(mod_,OPENRAC_LOG_ERROR,"Native travel could not bind all resident frame-loop services");
    return ready;
}
bool OfficialTravel::available()const noexcept{
    return api_&&address_valid(mode_,4)&&address_valid(exit_,4)&&address_valid(skip_,4)&&
        address_valid(frames_,4)&&address_valid(pending_,4)&&address_valid(shared_,0x28)&&address_valid(menu_,4)&&
        address_valid(mode_frames_,4)&&address_valid(fade_,4)&&address_valid(white_fade_,4)&&address_valid(clock_paused_,4)&&
        roll_&&send_&&swap_&&init_chain_&&small_&&aa_&&large_&&pad_&&update_&&dispatch_&&draw_&&reset_&&
        card_&&menu_tick_&&clock_&&flush_&&audio_&&sound_flush_&&sync_&&vsync_;
}
bool OfficialTravel::current_origin()const noexcept{return api_&&api_->loaded_level&&api_->loaded_level()==origin_;}
bool OfficialTravel::frame_origin()noexcept{
    if(current_origin())return true;
    state_=State::Failed;in_frame_=false;return false;
}
void OfficialTravel::restore_fade()noexcept{
    write<float>(fade_,saved_fade_);write<float>(white_fade_,saved_white_fade_);
}
bool OfficialTravel::begin(NativeTravel original,int provisional,int carrier){
    if((state_!=State::Idle&&state_!=State::Finished&&state_!=State::Failed)||in_frame_||!original||!carrier_valid(carrier)||!bind())return false;
    const int level=api_->loaded_level();
    if(!destination_valid(provisional)||provisional==level||read<int>(exit_)||
       (read<int>(mode_)!=3&&read<int>(mode_)!=6)||read<int>(shared_+0x20)!=0){
        if(api_->log){char message[192];std::snprintf(message,sizeof message,"Native travel prepare refused: origin=%d target=%d mode=%d exit=%d ship-state=%d",level,provisional,read<int>(mode_),read<int>(exit_),read<int>(shared_+0x20));api_->log(mod_,OPENRAC_LOG_ERROR,message);}
        return false;
    }
    original_=original;origin_=level;destination_=-1;carrier_=carrier;saved_pending_=read<int>(pending_);
    pumped_frames_=0;state_=State::Takeoff;
    write<std::int16_t>(shared_+disc::ship_variant_offset,std::int16_t(carrier-531));
    // The ordinary native menu has already closed. Its native function sets
    // ship state 3; keeping this hook stack owns the outer level dispatcher.
    original_(provisional);
    return true;
}
void OfficialTravel::capture_pad(int port,const std::uint8_t* report,std::uint32_t size)noexcept{
    if(port)return;
    // OpenRAC's pad callback uses the game's 18-byte report. Its first two
    // bytes are active-low buttons; the next four are RX, RY, LX and LY.
    // The console's serial status/header bytes are not part of this report.
    held_=0;
    analog_.fill(128);
    if(!report||size<2)return;
    held_=std::uint16_t(~(std::uint16_t(report[0])|(std::uint16_t(report[1])<<8)));
    if(size>=6)std::memcpy(analog_.data(),report+2,4);
}
void OfficialTravel::pump_begin(){
    if(!frame_origin()||!available()||in_frame_)throw std::runtime_error("Native travel frame ownership unavailable");
    in_frame_=true;audio_updated_=false;origin_drawn_=false;roll_();write<int>(skip_,0);
    send_();swap_();small_();aa_();large_();sound_flush_();pad_();
}
void OfficialTravel::update_takeoff(){
    if(!in_frame_||(state_!=State::Takeoff&&state_!=State::Returning))return;
    if(!frame_origin())return;
    const int mode=read<int>(mode_);
    update_();if(!frame_origin())return;
    dispatch_();audio_updated_=true;origin_drawn_=true;
    if(read<int>(mode_)!=mode)write<std::uint32_t>(mode_frames_,0);
    else write<std::uint32_t>(mode_frames_,read<std::uint32_t>(mode_frames_)+1u);
}
void OfficialTravel::draw_origin(){
    if(!in_frame_)throw std::runtime_error("Native draw requires an owned frame");
    if(!frame_origin()||origin_drawn_||read<int>(skip_))return;
    // Held-world props need the normal render path, but native departure's
    // final black/white fade must not cover the separate flight camera.
    if(state_==State::Held){write<float>(fade_,0.f);write<float>(white_fade_,0.f);}
    draw_();
    origin_drawn_=true;
}
void OfficialTravel::pump_end(){
    if(!in_frame_||!frame_origin())return;
    if(!audio_updated_)audio_();
    if(read<int>(skip_)){
        sync_(1);init_chain_();in_frame_=false;++pumped_frames_;return;
    }
    card_();menu_tick_();flush_();
    sync_(1);vsync_(0);
    // VSync runs public on_frame callbacks and tools; a level may have changed.
    if(!frame_origin())return;
    write<std::uint32_t>(frames_,read<std::uint32_t>(frames_)+1u);clock_();write<int>(clock_paused_,0);reset_();
    in_frame_=false;++pumped_frames_;
}
bool OfficialTravel::takeoff_finished()const noexcept{
    return state_==State::Takeoff&&current_origin()&&read<int>(exit_)!=0;
}
bool OfficialTravel::hold_world()noexcept{
    if(!takeoff_finished()||in_frame_)return false;
    // No original update_play is called by this owned loop. Normal draw and
    // host VSync still capture props, window events, input and rendering.
    write<int>(exit_,0);write<int>(mode_,0);write<int>(menu_,0);
    saved_fade_=read<float>(fade_);saved_white_fade_=read<float>(white_fade_);
    write<float>(fade_,0.f);write<float>(white_fade_,0.f);
    write<int>(pending_,origin_);state_=State::Held;return true;
}
int OfficialTravel::run_free_flight(const OfficialLoopSource& source){
    if(!source.tick||!source.draw||(state_!=State::Held&&!hold_world()))return OPENRAC_HOOK_UNKNOWN;
    struct Closing {const OfficialLoopSource& source;~Closing(){if(source.closing)try{source.closing(source.user);}catch(...){}}} closing{source};
    try{
        for(;;){
            if(!frame_origin())return OPENRAC_HOOK_UNKNOWN;
            pump_begin();
            const int running=source.tick(source.user,1.f/60.f,held_,analog_.data());
            if(!frame_origin())return OPENRAC_HOOK_UNKNOWN;
            source.draw(source.user,512,416);draw_origin();pump_end();
            if(!frame_origin())return OPENRAC_HOOK_UNKNOWN;
            if(!running)return OPENRAC_HOOK_OK;
        }
    }catch(...){if(in_frame_)try{pump_end();}catch(...){in_frame_=false;}return OPENRAC_HOOK_UNKNOWN;}
}
bool OfficialTravel::commit(int destination,int carrier)noexcept{
    if(state_!=State::Held||in_frame_||!current_origin()||!destination_valid(destination)||!carrier_valid(carrier))return false;
    destination_=destination;carrier_=carrier;
    restore_fade();
    write<std::int16_t>(shared_+disc::ship_variant_offset,std::int16_t(carrier-531));
    write<int>(pending_,destination);write<int>(exit_,1);write<int>(mode_,6);
    state_=State::Committed;return true;
}
bool OfficialTravel::cancel(){
    if(state_!=State::Held||in_frame_||!current_origin()||!original_)return false;
    restore_fade();
    write<int>(exit_,0);write<int>(pending_,origin_);
    write<std::int16_t>(shared_+disc::ship_variant_offset,std::int16_t(carrier_-531));
    state_=State::Returning;original_(origin_);return true;
}
bool OfficialTravel::returning_finished()noexcept{
    if(state_!=State::Returning||!current_origin()||read<int>(mode_)!=0)return false;
    write<int>(exit_,0);write<int>(pending_,saved_pending_);state_=State::Finished;return true;
}
void OfficialTravel::on_init_transition(int mode,NativeTravel original){
    if(!original)return;
    const bool retain=(state_==State::Committed||state_==State::Returning)&&carrier_valid(carrier_);
    if(retain)write<std::int16_t>(shared_+disc::ship_variant_offset,std::int16_t(carrier_-531));
    original(mode);
    if(retain)write<std::int16_t>(shared_+disc::ship_variant_offset,std::int16_t(carrier_-531));
}
void OfficialTravel::observe()noexcept{
    if((state_==State::Takeoff||state_==State::Held||state_==State::Returning)&&!current_origin()){
        state_=State::Failed;in_frame_=false;return;
    }
    // A caller may retain the native same-origin fallback after a takeoff
    // timeout. Once that landing ends the adapter must permit another trip.
    if((state_==State::Takeoff||state_==State::Returning)&&current_origin()&&read<int>(mode_)==0&&!read<int>(exit_)){
        write<int>(pending_,saved_pending_);state_=State::Finished;return;
    }
    if(state_==State::Committed&&api_&&api_->loaded_level&&api_->loaded_level()==destination_&&bind()&&read<int>(mode_)==0)
        state_=State::Finished;
}
}
