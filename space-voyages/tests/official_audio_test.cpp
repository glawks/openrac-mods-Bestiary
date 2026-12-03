// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_audio.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
using namespace spacevoyages;
namespace {
std::vector<std::uint8_t> memory(0x2000000);int level=3,loads{},plays{},stops{},music_starts{},music_stops{},track{},volume{};bool paused{};
struct Voice {bool live=true;float gain{},pitch{};};std::map<std::uint32_t,Voice> voices;std::uint32_t next=10;
void check(bool value){if(!value)std::abort();}
template<class T>void put(unsigned at,T value){std::memcpy(memory.data()+at,&value,sizeof value);}
template<class T>T get(unsigned at){T value{};std::memcpy(&value,memory.data()+at,sizeof value);return value;}
std::uint32_t relocate(std::uint32_t value){return value;}
int loaded(){return level;}
int load(openrac_mod*,const char*){return loads++;}
std::uint32_t play(openrac_mod*,int,float gain,float pitch,int){++plays;const auto id=next++;voices[id]={true,gain,pitch};return id;}
int set(openrac_mod*,std::uint32_t id,float gain,float pitch){if(!voices[id].live)return OPENRAC_HOOK_UNKNOWN;voices[id].gain=gain;voices[id].pitch=pitch;return OPENRAC_HOOK_OK;}
void stop(openrac_mod*,std::uint32_t id){++stops;voices[id].live=false;}
void music_start(int id,int flags,int gain){++music_starts;track=id;volume=gain;put<std::uint32_t>(0x1517d0+0x34,1234);put<std::int16_t>(0x1517d0+0x38,std::int16_t(id));put<std::int16_t>(0x1517d0+0x3c,std::int16_t(flags));}
void music_stop(){++music_stops;put<std::uint32_t>(0x1517d0+0x34,0);}
void music_pause(int){paused=true;}void music_unpause(){paused=false;}
void* function(const char* name){
 if(!std::strcmp(name,"func_00216A90"))return reinterpret_cast<void*>(&music_start);
 if(!std::strcmp(name,"func_00216D88"))return reinterpret_cast<void*>(&music_stop);
 if(!std::strcmp(name,"func_00216EF0"))return reinterpret_cast<void*>(&music_pause);
 if(!std::strcmp(name,"func_00216F28"))return reinterpret_cast<void*>(&music_unpause);
 return nullptr;
}
}
int main(){
 openrac_api api{};api.size=sizeof api;api.api_major=1;api.api_minor=42;api.game="rac1";api.version="pal";api.memory=memory.data();
 api.function=function;api.relocate_data=relocate;api.loaded_level=loaded;api.sound_load=load;api.sound_play=play;api.sound_set=set;api.sound_stop=stop;
 SceneAudioAssets assets;std::array<OfficialAudioFile,scene_audio_clip_count> files;
 for(std::size_t i=0;i<files.size();++i){assets.clips[i].samples={1,2,3,4};assets.clips[i].sample_rate=48000;assets.clips[i].channels=1;files[i].path="native/synthetic.wav";}
 files[1].loop_path="native/synthetic-loop.wav";
 OfficialAudio audio(&api,nullptr);audio.configure(assets,files,{101,202});check(audio.supported()&&audio.native_music_supported());
 const auto backend=audio.backend();
 const auto create=[&](unsigned index){const auto& clip=assets.clips[index];return backend.create(backend.user,{clip.sample_rate,clip.channels,clip.samples.data(),clip.samples.size(),0,clip.samples.size()});};
 const auto effect=create(1);check(effect==2&&loads==2);check(create(1)==effect&&loads==2);
 SceneAudioParams parameters;parameters.loop=true;parameters.gain=.7f;
 const auto effect_voice=backend.play(backend.user,effect,parameters);check(effect_voice&&plays==1);
 const auto native=next-1;check(voices[native].gain==.7f&&voices[native].pitch==1);
 check(backend.pause(backend.user,true)&&voices[native].gain==0&&voices[native].pitch==0);
 check(backend.pause(backend.user,false)&&voices[native].gain==.7f&&voices[native].pitch==1);
 voices[native].live=false;check(backend.playing(backend.user,effect_voice)&&plays==2); // intro becomes loop without changing caller token
 check(backend.stop(backend.user,effect_voice)&&!backend.playing(backend.user,effect_voice));
 const unsigned table=0x137c80+0x2aa8;put<unsigned>(table+8,19);put<unsigned>(table+12,20);
 put<std::int16_t>(0x1517d0+0x38,5);put<std::int16_t>(0x1517d0+0x3a,768);put<std::int16_t>(0x1517d0+0x3c,1);
 const int effect_calls=plays;const auto music=create(0);parameters={};parameters.loop=true;parameters.music=true;
 const auto music_voice=backend.play(backend.user,music,parameters);
 check(music_voice&&music_starts==1&&track==2&&volume==1024&&plays==effect_calls);
 check(get<unsigned>(table+8)==101&&get<unsigned>(table+12)==202&&backend.playing(backend.user,music_voice));
 check(backend.pause(backend.user,true)&&paused);check(backend.pause(backend.user,false)&&!paused);
 check(backend.stop(backend.user,music_voice)&&get<unsigned>(table+8)==19&&get<unsigned>(table+12)==20&&track==5&&volume==768);
 check(music_starts==2&&music_stops==2&&!audio.native_music_active());
 put<std::int16_t>(0x1517d0+0x38,5);check(backend.play(backend.user,music,parameters));
 const int stop_count=music_stops;level=1;put<unsigned>(table+8,88);put<unsigned>(table+12,99);audio.close();
 check(music_stops==stop_count&&get<unsigned>(table+8)==88&&get<unsigned>(table+12)==99);
 api.size=offsetof(openrac_api,sound_stop);OfficialAudio unavailable(&api,nullptr);check(!unavailable.supported());
 std::puts("PASS: official effect files/cache/voice ownership/pause, native Music-group route independent of effects calls, TOC restoration and level-change safety");
}
