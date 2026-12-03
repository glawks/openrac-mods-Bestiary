// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_audio.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>

namespace spacevoyages {
namespace {
constexpr std::uint32_t music_voice=0xffffffffu;
bool address_valid(std::uint32_t at,std::size_t bytes){return at>=0x10000&&at<=0x2000000-bytes;}
template<class T>T read(const openrac_api* api,std::uint32_t at){T value{};if(api&&api->memory&&address_valid(at,sizeof value))std::memcpy(&value,api->memory+at,sizeof value);return value;}
template<class T>void write(const openrac_api* api,std::uint32_t at,T value){if(api&&api->memory&&address_valid(at,sizeof value))std::memcpy(api->memory+at,&value,sizeof value);}
bool valid_parameters(const SceneAudioParams& p){return std::isfinite(p.gain)&&p.gain>=0&&p.gain<=8&&std::isfinite(p.pitch)&&p.pitch>=0&&p.pitch<=8&&std::isfinite(p.pan)&&std::abs(p.pan)<=1;}
}
OfficialAudio::OfficialAudio(const openrac_api* api,openrac_mod* mod)noexcept:api_(api),mod_(mod){}
void OfficialAudio::configure(const SceneAudioAssets& assets,std::array<OfficialAudioFile,scene_audio_clip_count> files,OfficialMusicSource source){
    close();assets_=&assets;files_=std::move(files);source_=source;clips_={};
}
bool OfficialAudio::supported()const noexcept{
    return api_&&api_->size>=offsetof(openrac_api,sound_stop)+sizeof api_->sound_stop&&api_->api_major==1&&
        api_->api_minor>=12&&api_->sound_load&&api_->sound_play&&api_->sound_set&&api_->sound_stop;
}
bool OfficialAudio::native_music_supported()noexcept{
    if(!supported()||!api_->memory||!api_->function||!api_->relocate_data||!api_->loaded_level||
       !api_->game||!api_->version||std::strcmp(api_->game,"rac1")||std::strcmp(api_->version,"pal")||
       !source_.intro_sector||!source_.loop_sector||source_.intro_sector>=0x400000||source_.loop_sector>=0x400000)return false;
    // PAL source names: game/audio/music.c; executable.h maps these exact
    // resident C signatures. Music uses the native primary VAG stream/group.
    music_start_=reinterpret_cast<MusicStart>(api_->function("func_00216A90"));
    music_stop_=reinterpret_cast<Step>(api_->function("func_00216D88"));
    music_pause_=reinterpret_cast<Pause>(api_->function("func_00216EF0"));
    music_unpause_=reinterpret_cast<Step>(api_->function("func_00216F28"));
    table_=api_->relocate_data(0x00137c80)+0x2aa8;record_=api_->relocate_data(0x001517d0);
    return music_start_&&music_stop_&&music_pause_&&music_unpause_&&address_valid(table_,16)&&address_valid(record_,0x90);
}
std::uint32_t OfficialAudio::create(const SceneAudioPcmView& pcm){
    if(!supported()||!assets_||!pcm.samples||!pcm.frames||(pcm.channels!=1&&pcm.channels!=2))return 0;
    std::size_t index=scene_audio_clip_count;
    for(std::size_t i=0;i<assets_->clips.size();++i){const auto& clip=assets_->clips[i];
        if(clip.channels&&!clip.samples.empty()&&clip.samples.data()==pcm.samples&&clip.sample_rate==pcm.sample_rate&&
           clip.channels==pcm.channels&&clip.samples.size()/clip.channels==pcm.frames){index=i;break;}}
    if(index==scene_audio_clip_count)return 0;
    if(index==std::size_t(SceneAudioClipId::Music))return native_music_supported()?std::uint32_t(index+1):0;
    auto& clip=clips_[index];const auto& file=files_[index];
    if(clip.intro<0){if(file.path.empty())return 0;clip.intro=api_->sound_load(mod_,file.path.c_str());if(clip.intro<0)return 0;}
    if(!file.loop_path.empty()&&clip.loop<0){
        clip.loop=file.loop_path==file.path?clip.intro:api_->sound_load(mod_,file.loop_path.c_str());if(clip.loop<0)return 0;
    }
    return std::uint32_t(index+1);
}
bool OfficialAudio::start_music(){
    if(music_active_)return true;
    if(!native_music_supported())return false;
    music_level_=api_->loaded_level();if(music_level_<1||music_level_>18)return false;
    previous_track_=read<std::int16_t>(api_,record_+0x38);
    previous_volume_=read<std::int16_t>(api_,record_+0x3a);previous_flags_=read<std::int16_t>(api_,record_+0x3c);
    previous_intro_=read<std::uint32_t>(api_,table_+8);previous_loop_=read<std::uint32_t>(api_,table_+12);
    // Stop waits for pending stream opens and flushes before the table changes.
    // Only the two verified music locations are replaced; no disc/host files
    // or persistent game state are written. Music_Update starts track+1 for
    // the body, preserving the original intro->loop streaming mechanism.
    music_stop_();write(api_,table_+8,source_.intro_sector);write(api_,table_+12,source_.loop_sector);
    music_active_=true;music_start_(2,1,0x400);if(paused_)music_pause_(0);return true;
}
void OfficialAudio::stop_music()noexcept{
    if(!music_active_)return;
    music_active_=false;
    // A changed level owns new TOC/music records: never restore an old level's
    // values over it. Normal Session teardown calls close BEFORE native travel.
    if(!api_||!api_->loaded_level||api_->loaded_level()!=music_level_)return;
    try{if(music_stop_)music_stop_();}catch(...){}
    write(api_,table_+8,previous_intro_);write(api_,table_+12,previous_loop_);
    if(previous_track_>=0&&previous_track_<64&&previous_volume_>=0){
        try{music_start_(previous_track_,previous_flags_,previous_volume_);}catch(...){}
    }
}
OfficialAudio::Voice* OfficialAudio::find(std::uint32_t token)noexcept{
    for(auto& voice:voices_)if(token&&voice.token==token)return &voice;return nullptr;
}
bool OfficialAudio::apply(Voice& voice){
    const auto& p=voice.parameters;const bool paused=paused_||p.paused;
    return api_->sound_set(mod_,voice.native,paused?0.f:p.gain,paused?0.f:p.pitch)==OPENRAC_HOOK_OK;
}
std::uint32_t OfficialAudio::play(std::uint32_t clip_id,const SceneAudioParams& p){
    if(!supported()||!valid_parameters(p)||!clip_id||clip_id>clips_.size())return 0;
    const auto index=std::size_t(clip_id-1);
    if(index==std::size_t(SceneAudioClipId::Music)){
        if(!p.music||std::abs(p.gain-1.f)>.00001f||std::abs(p.pitch-1.f)>.00001f||!start_music())return 0;
        return music_voice;
    }
    Voice* slot=nullptr;
    for(auto& voice:voices_){if(voice.token&&!playing(voice.token))voice={};if(!voice.token&&!slot)slot=&voice;}
    if(!slot||!next_voice_||next_voice_==music_voice||clips_[index].intro<0)return 0;
    const bool intro=p.loop&&clips_[index].loop>=0;
    const bool paused=paused_||p.paused;
    const auto native=api_->sound_play(mod_,clips_[index].intro,paused?0.f:p.gain,paused?0.f:p.pitch,p.loop&&!intro?1:0);
    if(!native)return 0;
    *slot={next_voice_++,native,index,p,intro};return slot->token;
}
int OfficialAudio::set(std::uint32_t token,const SceneAudioParams& p){
    if(!valid_parameters(p))return 0;
    if(token==music_voice)return music_active_&&p.music&&std::abs(p.gain-1.f)<.00001f&&std::abs(p.pitch-1.f)<.00001f;
    auto* voice=find(token);if(!voice)return 0;voice->parameters=p;
    return apply(*voice)||playing(token);
}
int OfficialAudio::playing(std::uint32_t token){
    if(token==music_voice)return music_active_&&api_->loaded_level()==music_level_&&read<std::uint32_t>(api_,record_+0x34)!=0;
    auto* voice=find(token);if(!voice)return 0;
    if(apply(*voice))return 1;
    if(voice->intro&&clips_[voice->clip].loop>=0){
        const auto& p=voice->parameters;const bool paused=paused_||p.paused;
        voice->native=api_->sound_play(mod_,clips_[voice->clip].loop,paused?0.f:p.gain,paused?0.f:p.pitch,1);
        voice->intro=false;if(voice->native)return 1;
    }
    *voice={};return 0;
}
int OfficialAudio::stop(std::uint32_t token){
    if(token==music_voice){stop_music();return 1;}
    if(!token){for(auto& voice:voices_)if(voice.token){api_->sound_stop(mod_,voice.native);voice={};}stop_music();return 1;}
    auto* voice=find(token);if(!voice)return 0;api_->sound_stop(mod_,voice->native);*voice={};return 1;
}
int OfficialAudio::pause(bool paused){
    paused_=paused;
    if(music_active_){if(paused)music_pause_(0);else music_unpause_();}
    bool valid=true;for(auto& voice:voices_)if(voice.token&&!apply(voice)){if(!playing(voice.token))voice={};}
    return valid?1:0;
}
void OfficialAudio::close()noexcept{
    try{if(supported())stop(0);}catch(...){}
    stop_music();voices_={};paused_=false;
}
SceneAudioBackend OfficialAudio::backend()noexcept{
    return {this,
        +[](void* user,const SceneAudioPcmView& pcm){return static_cast<OfficialAudio*>(user)->create(pcm);},
        +[](void*,std::uint32_t clip){return int(clip>0&&clip<=scene_audio_clip_count);}, // SDK clips cached until mod unload
        +[](void* user,std::uint32_t clip,const SceneAudioParams& p){return static_cast<OfficialAudio*>(user)->play(clip,p);},
        +[](void* user,std::uint32_t voice,const SceneAudioParams& p){return static_cast<OfficialAudio*>(user)->set(voice,p);},
        +[](void* user,std::uint32_t voice){return static_cast<OfficialAudio*>(user)->stop(voice);},
        +[](void* user,bool paused){return static_cast<OfficialAudio*>(user)->pause(paused);},
        +[](void* user,std::uint32_t voice){return static_cast<OfficialAudio*>(user)->playing(voice);}
    };
}
}
