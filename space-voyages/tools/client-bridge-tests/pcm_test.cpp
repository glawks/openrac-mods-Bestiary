// SPDX-License-Identifier: GPL-3.0-or-later
// Real CPU mixer output, no audio device or game memory is involved.
#include "audio/transient_pcm.h"
#include "tests/check.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <new>
namespace {bool count_allocations{};std::size_t allocations{};}
void* operator new(std::size_t size){if(count_allocations)++allocations;if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
using openrac::audio::TransientPcm;
namespace {
constexpr std::array<std::int32_t,2> full{1024,1024};
openrac_transient_audio_params params(unsigned flags=0,unsigned group=0){return {sizeof(openrac_transient_audio_params),flags,group,1,1,0};}
openrac_transient_audio_pcm pcm(const std::int16_t* samples,std::uint64_t frames,std::uint32_t rate=48000,std::uint32_t channels=1){return {sizeof(openrac_transient_audio_pcm),rate,channels,samples,frames,0,0};}
bool silence(std::span<const std::int16_t> samples){return std::all_of(samples.begin(),samples.end(),[](auto n){return n==0;});}
void ownership_and_output(){
    TransientPcm m;int owner=1,other=2;std::array<std::int16_t,6> source{0,1000,2000,3000,4000,5000};
    const auto view=pcm(source.data(),source.size());auto p=params();
    CHECK(!m.begin(nullptr)&&m.begin(&owner)&&!m.begin(&other));
    CHECK(!m.create(&other,TransientPcm::copy(&view)));
    const auto clip=m.create(&owner,TransientPcm::copy(&view));CHECK(clip&&m.clips()==1&&m.bytes()==12&&!m.takeover());
    source[1]=123; // Host sample copy is independent of the mod's lifetime/changes.
    CHECK(!m.play(&other,clip,&p)&&!m.release(&other,clip)&&!m.pause(&other,true));
    const auto voice=m.play(&owner,clip,&p);CHECK(voice&&m.playing(&owner,voice)&&!m.playing(&other,voice)&&m.takeover());
    std::array<std::int16_t,4> out{};m.render(out,full);CHECK((out==std::array<std::int16_t,4>{0,0,1000,1000}));
    openrac_transient_audio_stats stats{};stats.size=sizeof(stats);CHECK(m.stats(&owner,&stats));
    CHECK(stats.clips==1&&stats.voices==1&&stats.rendered_frames==2&&stats.nonzero_frames==1&&std::abs(stats.peak-1000.f/32768)<1e-7);
    CHECK(!m.stats(&other,&stats));
    CHECK(m.pause(&owner,true));std::array<std::int16_t,20> paused{};paused.fill(999);m.render(paused,full);CHECK(silence(paused)&&m.playing(&owner,voice));
    CHECK(m.stats(&owner,&stats)&&stats.paused==1&&stats.rendered_frames==12&&stats.nonzero_frames==1);
    CHECK(m.pause(&owner,false));m.render(out,full);CHECK((out==std::array<std::int16_t,4>{2000,2000,3000,3000}));
    p.flags=OPENRAC_TRANSIENT_AUDIO_PAUSED;CHECK(m.set(&owner,voice,&p));m.render(out,full);CHECK(silence(out));
    p.flags=0;CHECK(m.set(&owner,voice,&p));m.render(out,full);CHECK((out==std::array<std::int16_t,4>{4000,4000,5000,5000}));CHECK(!m.playing(&owner,voice));
    m.end(&other);CHECK(m.owns(&owner)&&m.clips()==1);m.end(&owner);CHECK(!m.takeover()&&!m.voices()&&!m.clips()&&!m.bytes());
    CHECK(m.begin(&owner)&&!m.play(&owner,clip,&p));const auto new_clip=m.create(&owner,TransientPcm::copy(&view));CHECK(new_clip&&new_clip!=clip);m.end(&owner);
}
void authored_intro_loop(){
    int owner=0;TransientPcm m;CHECK(m.begin(&owner));constexpr std::int16_t source[]={0,1000,2000,3000,4000,5000};auto view=pcm(source,6);view.loop_begin_frame=2;view.loop_end_frame=5;
    auto p=params(OPENRAC_TRANSIENT_AUDIO_LOOP,1);const auto clip=m.create(&owner,TransientPcm::copy(&view)),voice=m.play(&owner,clip,&p);CHECK(voice);
    std::array<std::int16_t,20> out{};m.render(out,full);const std::array<int,10> expected{0,1000,2000,3000,4000,2000,3000,4000,2000,3000};
    for(std::size_t i=0;i<expected.size();++i)CHECK(out[i*2]==expected[i]&&out[i*2+1]==expected[i]);
    CHECK(m.stop(&owner,voice));p.flags=0;CHECK(m.play(&owner,clip,&p));m.render(out,full);CHECK(out[10]==5000&&silence(std::span(out).subspan(12)));
    CHECK(m.release(&owner,clip)&&m.voices()==0&&m.bytes()==0);m.end(&owner);
}
void resampling_pitch_pan_volume(){
    int owner=0;TransientPcm m;CHECK(m.begin(&owner));constexpr std::int16_t source[]={0,1000,2000,3000,4000,5000};
    const auto view=pcm(source,6,24000);const auto clip=m.create(&owner,TransientPcm::copy(&view));auto p=params();auto voice=m.play(&owner,clip,&p);CHECK(voice);
    std::array<std::int16_t,8> out{};m.render(out,full);CHECK((out==std::array<std::int16_t,8>{0,0,500,500,1000,1000,1500,1500}));
    CHECK(m.stop(&owner,0));p.pitch=4;p.pan=1;voice=m.play(&owner,clip,&p);m.render(out,full);CHECK((out==std::array<std::int16_t,8>{0,0,0,2000,0,4000,0,0}));
    constexpr std::int16_t stereo[]={1000,-2000,1000,-2000};auto stereo_view=pcm(stereo,2,48000,2);const auto stereo_clip=m.create(&owner,TransientPcm::copy(&stereo_view));
    p=params(OPENRAC_TRANSIENT_AUDIO_LOOP);voice=m.play(&owner,stereo_clip,&p);m.render(out,{512,1024});CHECK(out[0]==250&&out[1]==-500); // Native master-volume square law.
    p.group=1;CHECK(m.set(&owner,voice,&p));m.render(out,{0,1024});CHECK(out[0]==1000&&out[1]==-2000);m.render(out,{1024,0});CHECK(silence(out));
    CHECK(m.stop(&owner,0));constexpr std::int16_t loud[]={30000};auto loud_view=pcm(loud,1);const auto loud_clip=m.create(&owner,TransientPcm::copy(&loud_view));p=params(OPENRAC_TRANSIENT_AUDIO_LOOP);
    CHECK(m.play(&owner,loud_clip,&p)&&m.play(&owner,loud_clip,&p));m.render(out,full);CHECK(out[0]==32767&&out[1]==32767);m.end(&owner);
}
void invalid_and_bounded_noalloc(){
    int owner=0;TransientPcm m;CHECK(m.begin(&owner));constexpr std::int16_t sample[]={100,200,300,400};const auto good=pcm(sample,4);auto p=params(OPENRAC_TRANSIENT_AUDIO_LOOP);
    for(int bad=0;bad<10;++bad){auto view=good;switch(bad){case 0:view.size=0;break;case 1:view.samples=nullptr;break;case 2:view.frames=0;break;case 3:view.frames=UINT64_MAX;break;
        case 4:view.sample_rate=7999;break;case 5:view.sample_rate=96001;break;case 6:view.channels=3;break;case 7:view.loop_begin_frame=4;break;case 8:view.loop_end_frame=5;break;default:view.loop_begin_frame=2;view.loop_end_frame=1;}
        CHECK(TransientPcm::copy(&view).samples.empty());}
    const auto clip=m.create(&owner,TransientPcm::copy(&good));CHECK(clip);
    for(int bad=0;bad<8;++bad){auto q=p;switch(bad){case 0:q.size=0;break;case 1:q.flags=4;break;case 2:q.group=2;break;case 3:q.gain=NAN;break;case 4:q.gain=4.01f;break;case 5:q.pitch=.24f;break;case 6:q.pitch=4.01f;break;default:q.pan=-1.1f;}
        CHECK(!m.play(&owner,clip,&q));}
    std::array<std::uint32_t,64> voices{};std::array<std::int16_t,800> out{};
    count_allocations=true;
    for(auto& voice:voices){voice=m.play(&owner,clip,&p);CHECK(voice);}
    CHECK(!m.play(&owner,clip,&p));
    for(int i=0;i<100;++i){m.render(out,full);CHECK(m.set(&owner,voices[0],&p));CHECK(m.pause(&owner,true));m.render(out,full);CHECK(silence(out));CHECK(m.pause(&owner,false));}
    CHECK(m.stop(&owner,0)&&m.voices()==0);count_allocations=false;CHECK(!allocations);
    std::array<std::uint32_t,16> clips{};clips[0]=clip;for(std::size_t i=1;i<clips.size();++i){clips[i]=m.create(&owner,TransientPcm::copy(&good));CHECK(clips[i]);}
    CHECK(!m.create(&owner,TransientPcm::copy(&good)));for(auto value:clips)CHECK(m.release(&owner,value));CHECK(!m.bytes()&&!m.clips());m.end(&owner);
}
}
int main(){ownership_and_output();authored_intro_loop();resampling_pitch_pan_volume();invalid_and_bounded_noalloc();
    std::puts("transient PCM: actual mixed samples/intro loop/resampling/master/pan/pause/owner/stale handles/capacity/zero render-play allocations checked; no device proof");return openrac::test::result();}
