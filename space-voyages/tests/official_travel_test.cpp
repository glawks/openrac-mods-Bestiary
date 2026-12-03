// SPDX-License-Identifier: GPL-3.0-or-later
#include "official_travel.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace spacevoyages;
namespace {
std::vector<std::uint8_t> memory(0x2000000);int level=3,original_target=-1,updates{},draws{},sounds{},starts{},ends{},init_variant=-1,chains{},clocks{},resets{},change_on_vsync=-1;
bool skip_update{};
void check(bool value){if(!value)std::abort();}
template<class T>void put(unsigned at,T value){std::memcpy(memory.data()+at,&value,sizeof value);}
template<class T>T get(unsigned at){T value{};std::memcpy(&value,memory.data()+at,sizeof value);return value;}
std::uint32_t relocate(std::uint32_t value){return value;}
std::uint32_t relocate_level(int,std::uint32_t value){return value;}
int loaded(){return level;}
void step(){}
void begin_frame(){++starts;}
void draw(){++draws;}
void dispatch(){draw();}
void init_chain(){++chains;}
void clock(){++clocks;}
void reset(){++resets;}
int sound(){++sounds;return 0;}
int flush(){return 0;}
void sync(int){}
int vsync(int){++ends;if(change_on_vsync>=0){level=change_on_vsync;change_on_vsync=-1;}return 0;}
void update(){++updates;const int n=get<int>(0x13e138)+1;put<int>(0x13e138,n);
 if(skip_update){put<int>(0x15f6bc,1);skip_update=false;}
 if(get<int>(0x13e150)==8){if(n==2)put<int>(0x15f6a8,0);}else if(n==3)put<int>(0x15f650,1);}
void original(int target){original_target=target;put<int>(0x15f6a8,6);put<int>(0x13e138,0);put<int>(0x13e150,target==level?8:3);put<int>(0x15f6e4,target);put<float>(0x15f4fc,1.f);put<float>(0x15f500,.25f);}
void initialize(int){init_variant=get<std::int16_t>(0x13e156);put<std::int16_t>(0x13e156,0);}
void* function(const char* name){
 if(!std::strcmp(name,"func_L00_001F70F0"))return reinterpret_cast<void*>(&begin_frame);
 if(!std::strcmp(name,"func_00230A90"))return reinterpret_cast<void*>(&update);
 if(!std::strcmp(name,"func_00232200"))return reinterpret_cast<void*>(&dispatch);
 if(!std::strcmp(name,"func_002348E8"))return reinterpret_cast<void*>(&init_chain);
 if(!std::strcmp(name,"func_00228110"))return reinterpret_cast<void*>(&clock);
 if(!std::strcmp(name,"func_001F3D00"))return reinterpret_cast<void*>(&reset);
 if(!std::strcmp(name,"func_L00_001F91B0"))return reinterpret_cast<void*>(&draw);
 if(!std::strcmp(name,"func_0022DD68"))return reinterpret_cast<void*>(&sound);
 if(!std::strcmp(name,"func_0012DDC0"))return reinterpret_cast<void*>(&flush);
 if(!std::strcmp(name,"func_00234AC8"))return reinterpret_cast<void*>(&sync);
 if(!std::strcmp(name,"func_00122598"))return reinterpret_cast<void*>(&vsync);
 return reinterpret_cast<void*>(&step);
}
void boarding(){put<int>(0x15f6a8,3);put<int>(0x15f650,0);put<int>(0x13e150,0);put<int>(0x15f6e4,7);put<int>(0x15f6ac,0);put<int>(0x1d5f70,14);put<int>(0x1ba070,0x1234);}
void takeoff(OfficialTravel& travel){for(int i=0;i<3;++i){travel.pump_begin();travel.update_takeoff();travel.draw_origin();travel.pump_end();}check(travel.takeoff_finished());check(travel.hold_world());}
}
int main(){
 openrac_api api{};api.size=sizeof api;api.api_major=1;api.api_minor=42;api.game="rac1";api.version="pal";
 api.memory=memory.data();api.function=function;api.loaded_level=loaded;api.relocate_data=relocate;api.relocate_level_data=relocate_level;
 OfficialTravel travel(&api,nullptr,disc::pal);boarding();
 std::array<std::uint8_t,40> progress{};progress.fill(0x5a);std::memcpy(memory.data()+0x13de48,progress.data(),progress.size());
 check(!travel.begin(original,99,531)&&!travel.begin(original,3,531)&&!travel.begin(original,1,69));
 check(travel.prepare(original,1,532)&&original_target==1&&get<std::int16_t>(0x13e156)==1);
 takeoff(travel);check(level==3&&get<int>(0x15f650)==0&&get<int>(0x15f6a8)==0&&get<int>(0x15f6e4)==3);
 check(draws==3&&get<int>(0x15f6ac)==3&&get<int>(0x1d5f70)==0&&get<int>(0x1ba070)==0x1234);
 check(get<float>(0x15f4fc)==0.f&&get<float>(0x15f500)==0.f);
 const int before=updates;
 // Real host layout: two active-low buttons, RX/RY/LX/LY, then pressures.
 // Include Select and Start to catch report offsets that silently lose menus.
 const std::uint8_t report[18]{0xf6,0xbf,128,128,200,30};
 travel.capture_pad(0,report,sizeof report);
 struct Loop {int ticks{},draws{},closed{};} loop;
 OfficialLoopSource callbacks{&loop,
  +[](void* user,float seconds,std::uint16_t held,const std::uint8_t* analog){auto& x=*static_cast<Loop*>(user);check(seconds==1.f/60.f&&held==0x4009&&analog[2]==200&&analog[3]==30);return ++x.ticks<2?1:0;},
  +[](void* user,int w,int h){check(w==512&&h==416);++static_cast<Loop*>(user)->draws;},
  +[](void* user){++static_cast<Loop*>(user)->closed;}};
 check(travel.run_free_flight(callbacks)==OPENRAC_HOOK_OK&&loop.ticks==2&&loop.draws==2&&loop.closed==1);
 check(updates==before&&draws==5&&sounds==2&&starts==5&&ends==5);
 check(!travel.commit(99,531)&&travel.commit(1,533)&&get<int>(0x15f650)==1&&get<int>(0x15f6e4)==1);
 check(get<float>(0x15f4fc)==1.f&&get<float>(0x15f500)==.25f);
 travel.on_init_transition(8,initialize);check(init_variant==2&&get<std::int16_t>(0x13e156)==2);
 level=1;put<int>(0x15f6a8,0);travel.observe();check(travel.state()==OfficialTravel::State::Finished);
 check(std::memcmp(memory.data()+0x13de48,progress.data(),progress.size())==0);
 level=3;boarding();OfficialTravel cancel(&api,nullptr,disc::pal);check(cancel.begin(original,1,531));takeoff(cancel);
 check(cancel.cancel()&&original_target==3);for(int i=0;i<2;++i){cancel.pump_begin();cancel.update_takeoff();cancel.pump_end();}
 check(cancel.returning_finished()&&get<int>(0x15f650)==0&&get<int>(0x15f6e4)==7);
 check(get<int>(0x15f6ac)==0);
 boarding();OfficialTravel skipped(&api,nullptr,disc::pal);check(skipped.begin(original,1,531));
 const int end_before=ends,clock_before=clocks,reset_before=resets,frame_before=get<int>(0x15f4f8);
 skip_update=true;skipped.pump_begin();skipped.update_takeoff();skipped.draw_origin();skipped.pump_end();
 check(chains==1&&ends==end_before&&clocks==clock_before&&resets==reset_before&&get<int>(0x15f4f8)==frame_before);
 boarding();OfficialTravel interrupted(&api,nullptr,disc::pal);check(interrupted.begin(original,1,531));takeoff(interrupted);
 interrupted.capture_pad(0,report,sizeof report);
 const int interrupted_clock=clocks,interrupted_reset=resets;
 change_on_vsync=2;Loop stopped;callbacks.user=&stopped;
 check(interrupted.run_free_flight(callbacks)==OPENRAC_HOOK_UNKNOWN&&stopped.closed==1&&stopped.ticks==1);
 check(interrupted.state()==OfficialTravel::State::Failed&&clocks==interrupted_clock&&resets==interrupted_reset);
 check(!interrupted.commit(1,531)&&!interrupted.cancel());
 bool rejected=false;try{interrupted.pump_begin();}catch(...){rejected=true;}check(rejected);
 level=3;boarding();check(interrupted.begin(original,1,531));
 original(3);put<int>(0x15f6a8,0);interrupted.observe();
 check(interrupted.state()==OfficialTravel::State::Finished&&get<int>(0x15f6e4)==7);
 boarding();check(interrupted.begin(original,1,531));
 api.api_major=2;OfficialTravel unsupported(&api,nullptr,disc::pal);check(!unsupported.bind());
 std::puts("PASS: native travel/return, held world/fades, single draw, skip-frame branch, level-change unwind, pad order and progress preservation");
}
