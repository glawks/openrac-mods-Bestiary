// SPDX-License-Identifier: GPL-3.0-or-later
// CPU contract and retained-loader mocks only: no game, provider DLL or card.
#include "campaign_progress.hpp"
#include "garage_bridge.hpp"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <limits>
#include <new>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace loader_mock {
HMODULE WINAPI get_module(LPCWSTR);
BOOL WINAPI retain(DWORD,LPCWSTR,HMODULE*);
FARPROC WINAPI resolve(HMODULE,LPCSTR);
BOOL WINAPI release(HMODULE);
}
// Exercise the production header's lookup/retain/release control flow with
// explicit fake OS operations. The existing V1 fixture DLL stays unchanged.
#define GetModuleHandleW loader_mock::get_module
#define GetModuleHandleExW loader_mock::retain
#define GetProcAddress loader_mock::resolve
#define FreeLibrary loader_mock::release
#include "garage_provider.hpp"
#undef GetModuleHandleW
#undef GetModuleHandleExW
#undef GetProcAddress
#undef FreeLibrary
#endif
using namespace spacevoyages;
namespace {
unsigned checks{},v1_calls{},v2_calls{};std::size_t allocations{};
veldin_campaign_snapshot_v1 legacy{};
veldin_campaign_snapshot_v2 publication{};
int result_v2=1;
void require(bool value,const char* why){++checks;if(!value){std::fprintf(stderr,"campaign_progress_v2: %s\n",why);std::exit(1);}}
veldin_campaign_snapshot_v2 empty(){
    veldin_campaign_snapshot_v2 s{};s.size=sizeof s;s.version=VELDIN_CAMPAIGN_API_V2;s.source_native_level=-1;return s;
}
veldin_campaign_snapshot_v2 ready(bool persisted=false){
    auto s=empty();s.flags=VELDIN_CAMPAIGN_READY|VELDIN_CAMPAIGN_ACTIVE;
    s.generation=9;s.capture_revision=40;s.profile_revision=50;
    s.provenance=persisted?VELDIN_CAMPAIGN_SOURCE_PERSISTED:VELDIN_CAMPAIGN_SOURCE_LIVE;
    s.source_generation=persisted?0u:7u;s.source_native_level=2;std::memcpy(s.region,"pal",4);
    for(unsigned i=0;i<19;++i){s.coordinates[i]=std::uint8_t(i<8);s.visits[i]=std::uint8_t(i*13);}
    return s;
}
veldin_campaign_snapshot_v1 ready_v1(){
    auto v2=ready();veldin_campaign_snapshot_v1 s{};
    s.size=sizeof s;s.version=VELDIN_CAMPAIGN_API_V1;s.flags=v2.flags;s.generation=v2.generation;
    s.capture_revision=1;s.source_generation=v2.source_generation;s.source_native_level=v2.source_native_level;
    std::memcpy(s.region,v2.region,sizeof s.region);std::memcpy(s.coordinates,v2.coordinates,sizeof s.coordinates);std::memcpy(s.visits,v2.visits,sizeof s.visits);return s;
}
int query_v1(veldin_campaign_snapshot_v1* out,std::uint32_t bytes){
    ++v1_calls;require(out&&bytes==80,"legacy query uses exact80-byte buffer");*out=legacy;return 1;
}
int query_v2(veldin_campaign_snapshot_v2* out,std::uint32_t bytes){
    ++v2_calls;require(out&&bytes==96,"V2 query uses exact96-byte buffer");
    if(result_v2!=1)return result_v2;*out=publication;return 1;
}
int throwing_v2(veldin_campaign_snapshot_v2*,std::uint32_t){throw 7;}
bool cleared(const CampaignObservation& o){
    if(o.ready||o.active||o.travelling||o.generation||o.source_generation||o.capture_revision||
        o.profile_revision||o.provenance!=CampaignProvenance::Unknown||o.source_native_level!=-1)return false;
    for(const auto v:o.coordinates)if(v)return false;
    for(const auto v:o.visits)if(v)return false;
    return true;
}
void rejected(const veldin_campaign_snapshot_v2& s,CampaignReadStatus expected=CampaignReadStatus::InvalidSnapshot){
    CampaignObservation out{};out.ready=true;out.profile_revision=99;out.provenance=CampaignProvenance::Persisted;
    out.coordinates.fill(true);out.visits.fill(255);
    require(decode_campaign_snapshot(s,CampaignRegion::Pal,9,out)==expected,"invalid V2 rejected");
    require(cleared(out),"failure clears all old authority including provenance/profile");
}
void status(CampaignProgress& p,CampaignReadStatus expected,const char* why){
    require(p.poll(publication.generation)==expected,why);
    if(expected!=CampaignReadStatus::Ready)require(cleared(p.observation()),"failed/inactive poll exposes no old authority");
}
}
void* operator new(std::size_t bytes){++allocations;if(auto* p=std::malloc(bytes?bytes:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t bytes){return ::operator new(bytes);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
#ifdef _WIN32
namespace loader_mock {
bool loaded=true,retains=true,has_fleet=true,has_v1=true,has_v2=true;
unsigned retain_count{},release_count{},v1_lookups{},v2_lookups{};
GarageProvider* observed{};
HMODULE loaded_id(){return reinterpret_cast<HMODULE>(std::uintptr_t(0x100));}
HMODULE retained_id(){return reinterpret_cast<HMODULE>(std::uintptr_t(0x200));}
int fleet(veldin_garage_snapshot_v1*,std::uint32_t){return 0;}
template<class Function>FARPROC address(Function f){FARPROC out{};static_assert(sizeof out==sizeof f,"mock export pointer");std::memcpy(&out,&f,sizeof out);return out;}
HMODULE WINAPI get_module(LPCWSTR name){require(std::wcscmp(name,L"veldin_garage_preview.dll")==0,"look up only the already-loaded provider");return loaded?loaded_id():nullptr;}
BOOL WINAPI retain(DWORD flags,LPCWSTR address_value,HMODULE* out){
    ++retain_count;require(flags==GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS&&address_value==reinterpret_cast<LPCWSTR>(loaded_id()),"retain loaded provider by address without loading another instance");
    if(!retains)return FALSE;*out=retained_id();return TRUE;
}
FARPROC WINAPI resolve(HMODULE module,LPCSTR name){
    if(std::strcmp(name,garage_query_export)==0){require(module==loaded_id(),"fleet discovery uses loaded provider");return has_fleet?address(fleet):nullptr;}
    require(module==retained_id(),"optional campaign exports come only from retained module");
    if(std::strcmp(name,campaign_query_v2_export)==0){++v2_lookups;return has_v2?address(query_v2):nullptr;}
    require(std::strcmp(name,campaign_query_export)==0,"only reviewed optional campaign symbols resolved");++v1_lookups;return has_v1?address(query_v1):nullptr;
}
BOOL WINAPI release(HMODULE module){++release_count;require(module==retained_id(),"release only the retained module reference");require(observed&&!observed->campaign_supported(),"unbind campaign pointer before releasing provider");return TRUE;}
void exercise(){
    GarageProvider provider(GarageRegion::Pal);observed=&provider;publication=ready(true);legacy=ready_v1();
    const auto old_v1=v1_calls;
    require(provider.bind_loaded()&&provider.campaign_supported(),"retained V2 export is optional to fleet binding");
    require(retain_count==1&&v2_lookups==1&&v1_lookups==0,"present V2 prevents even resolving V1");
    require(provider.poll_campaign(9)==CampaignReadStatus::Ready&&provider.campaign_observation().provenance==CampaignProvenance::Persisted,"retained resolver supplies the real V2 callable");
    result_v2=0;require(provider.poll_campaign(9)==CampaignReadStatus::QueryFailed&&v1_calls==old_v1,"retained V2 failure cannot downgrade");result_v2=1;
    require(provider.bind_loaded()&&retain_count==1,"same binding retains exactly one module reference");provider.close();
    require(release_count==1&&!provider.bound(),"close releases reference and clears fleet binding");
    has_v2=false;require(provider.bind_loaded()&&provider.campaign_supported(),"absent V2 may bind legacy V1");
    require(v1_lookups==1&&provider.poll_campaign(9)==CampaignReadStatus::Ready&&v1_calls==old_v1+1,"V1 fallback runs only after absent V2 export");provider.close();
    has_v1=false;require(provider.bind_loaded()&&!provider.campaign_supported(),"provider without campaign exports keeps fleet support");
    require(provider.poll_campaign(9)==CampaignReadStatus::Unavailable,"missing optional services expose no authority");provider.close();
    loaded=false;const auto old_retains=retain_count;require(!provider.bind_loaded()&&retain_count==old_retains,"never load a missing provider");loaded=true;
    has_fleet=false;require(!provider.bind_loaded()&&retain_count==old_retains,"missing mandatory fleet export acquires no reference");has_fleet=true;
    retains=false;require(!provider.bind_loaded()&&!provider.campaign_supported(),"failed retain leaves no callable pointer");retains=true;
    require(release_count==3,"failed probes cannot release an unowned module");observed=nullptr;
}
}
#endif
int main(){
    static_assert(sizeof(veldin_campaign_snapshot_v1)==80&&sizeof(veldin_campaign_snapshot_v2)==96,"unchanged prefix ABI sizes");
    static_assert(offsetof(veldin_campaign_snapshot_v2,provenance)==80&&offsetof(veldin_campaign_snapshot_v2,reserved_v2)==84&&offsetof(veldin_campaign_snapshot_v2,profile_revision)==88,"exact V2 tail offsets");
    const auto live=ready(),persisted=ready(true);CampaignObservation out{};
    for(const auto source:{live,persisted}){
        require(decode_campaign_snapshot(source,CampaignRegion::Pal,9,out)==CampaignReadStatus::Ready,"LIVE and PERSISTED V2 accepted");
        require(out.provenance==static_cast<CampaignProvenance>(source.provenance)&&out.profile_revision==50&&out.capture_revision==40,"publish provenance and independent durable revisions without inventing fields");
        for(unsigned i=0;i<19;++i)require(out.coordinates[i]==(i<8)&&out.visits[i]==std::uint8_t(i*13),"copy all owned canonical data");
        for(unsigned size=0;size<96;++size){auto bad=source;bad.size=size;rejected(bad);}
        for(unsigned size:{97u,176u,std::numeric_limits<unsigned>::max()}){auto bad=source;bad.size=size;rejected(bad);}
        for(unsigned version:{0u,1u,3u,std::numeric_limits<unsigned>::max()}){auto bad=source;bad.version=version;rejected(bad);}
        for(unsigned bit=3;bit<32;++bit){auto bad=source;bad.flags|=1u<<bit;rejected(bad);}
        for(unsigned i=0;i<2;++i){auto bad=source;bad.reserved[i]=1;rejected(bad);}
        for(unsigned bit=0;bit<32;++bit){auto bad=source;bad.reserved_v2=1u<<bit;rejected(bad);}
        for(unsigned provenance:{0u,3u,4u,std::numeric_limits<unsigned>::max()}){auto bad=source;bad.provenance=provenance;rejected(bad);}
        for(unsigned i=0;i<19;++i)for(unsigned value=2;value<256;++value){auto bad=source;bad.coordinates[i]=std::uint8_t(value);rejected(bad);}
        for(unsigned i=0;i<19;++i)for(unsigned value=0;value<256;++value){auto valid=source;valid.visits[i]=std::uint8_t(value);require(decode_campaign_snapshot(valid,CampaignRegion::Pal,9,out)==CampaignReadStatus::Ready&&out.visits[i]==value,"every raw visit byte stays valid");}
        auto bad=source;bad.profile_revision=0;rejected(bad);bad=source;bad.capture_revision=0;rejected(bad);bad=source;bad.generation=0;rejected(bad);
        bad=source;bad.generation=8;rejected(bad,CampaignReadStatus::StaleGeneration);
        require(decode_campaign_snapshot(source,CampaignRegion::Pal,0,out)==CampaignReadStatus::StaleGeneration&&cleared(out),"caller generation0 cannot authorize persisted progress");
        for(int level:{-1,19,std::numeric_limits<int>::max()}){bad=source;bad.source_native_level=level;rejected(bad);}
        for(auto region:{CampaignRegion::Ntsc,CampaignRegion::Unknown})require(decode_campaign_snapshot(source,region,9,out)==CampaignReadStatus::WrongRegion&&cleared(out),"canonical PAL cannot cross regions");
    }
    auto s=live;s.source_generation=0;rejected(s);s=live;s.source_generation=10;rejected(s);
    s=persisted;s.source_generation=1;rejected(s);
    s=persisted;s.flags=VELDIN_CAMPAIGN_READY;require(decode_campaign_snapshot(s,CampaignRegion::Pal,9,out)==CampaignReadStatus::Ready&&!out.active,"pure decoder distinguishes READY from ACTIVE");
    s=empty();require(decode_campaign_snapshot(s,CampaignRegion::Pal,9,out)==CampaignReadStatus::NotReady&&cleared(out),"pre-journal UNREADY has no durable authority");
    s.profile_revision=1;rejected(s);s=empty();s.provenance=VELDIN_CAMPAIGN_SOURCE_PERSISTED;rejected(s);s=empty();s.reserved_v2=1;rejected(s);

    CampaignProgress p;legacy=ready_v1();publication=persisted;p.bind(query_v1,query_v2);
    status(p,CampaignReadStatus::Ready,"cold persisted Home uses current generation with source0");
    require(!v1_calls&&v2_calls==1,"V2 wins when both exports exist");
    std::array<bool,19> coordinates{};std::array<std::uint8_t,19> visits{};
    require(p.copy_coordinates(coordinates)&&!coordinates[18]&&p.copy_visits(visits)&&visits[18]==persisted.visits[18],"canonical pre-final Veldin survives raw Home differences");
    coordinates[0]=false;visits[0]=255;require(p.observation().coordinates[0]&&p.observation().visits[0]==0,"caller owns copy of arrays");
    const auto immutable=publication;const auto before_alloc=allocations;
    for(unsigned i=0;i<10000;++i)require(p.poll(9)==CampaignReadStatus::Ready,"repeated persisted observation stays usable");
    require(allocations==before_alloc&&std::memcmp(&immutable,&publication,sizeof publication)==0,"poll never allocates or alters provider bytes");
    publication.visits[0]=255;require(p.observation().visits[0]==0,"provider mutation after query cannot mutate owned observation");publication=immutable;
    publication.profile_revision=51;status(p,CampaignReadStatus::Ready,"Home/selection profile-only commit may advance without recapture");
    publication.profile_revision=50;status(p,CampaignReadStatus::StaleProfileRevision,"profile watermark cannot regress");publication.profile_revision=52;
    publication.coordinates[18]=1;status(p,CampaignReadStatus::InconsistentRevision,"profile advance cannot rewrite same capture payload");publication.coordinates[18]=0;
    publication.provenance=VELDIN_CAMPAIGN_SOURCE_LIVE;publication.source_generation=9;status(p,CampaignReadStatus::InconsistentRevision,"PersistedN cannot relabel as LiveN");
    publication.capture_revision=41;status(p,CampaignReadStatus::Ready,"first live recapture advances durableN and uses current native source");
    publication.capture_revision=40;status(p,CampaignReadStatus::StaleRevision,"durable capture never restarts after cold resume");publication.capture_revision=42;
    publication.source_generation=8;status(p,CampaignReadStatus::StaleSourceGeneration,"two LIVE observations cannot regress native source");
    publication.source_generation=9;publication.source_native_level=3;status(p,CampaignReadStatus::InconsistentRevision,"one LIVE source generation cannot name two worlds");publication.source_native_level=2;
    publication.provenance=VELDIN_CAMPAIGN_SOURCE_PERSISTED;publication.source_generation=0;status(p,CampaignReadStatus::Ready,"persisted0 is not compared as an older native world");
    publication.capture_revision=43;publication.provenance=VELDIN_CAMPAIGN_SOURCE_LIVE;publication.source_generation=8;status(p,CampaignReadStatus::StaleSourceGeneration,"persisted view cannot erase last LIVE source watermark");
    publication.source_generation=9;status(p,CampaignReadStatus::Ready,"LIVE monotonic source may resume after persisted view");
    publication.generation=10;publication.flags|=VELDIN_CAMPAIGN_TRAVELLING;status(p,CampaignReadStatus::Ready,"current world and travel flags may change without recapture");
    publication.generation=9;status(p,CampaignReadStatus::StaleGeneration,"matching caller cannot resurrect an old native load");publication.generation=10;
    publication.flags=VELDIN_CAMPAIGN_READY;status(p,CampaignReadStatus::Inactive,"non-Home READY stays unavailable for Home bypass");publication.flags|=VELDIN_CAMPAIGN_ACTIVE;
    status(p,CampaignReadStatus::Ready,"ACTIVE can appear late with same immutable capture");
    result_v2=0;status(p,CampaignReadStatus::QueryFailed,"failed V2 cannot expose last authority or fall back");result_v2=2;status(p,CampaignReadStatus::QueryFailed,"only exact return1 succeeds");result_v2=1;
    publication=empty();publication.profile_revision=1;status(p,CampaignReadStatus::InvalidSnapshot,"malformed UNREADY cannot reset watermarks");
    publication=persisted;status(p,CampaignReadStatus::StaleGeneration,"failed/invalid queries preserve prior lifetime watermark");
    publication=empty();status(p,CampaignReadStatus::NotReady,"explicit well-formed UNREADY clears capture lifetime");
    publication=persisted;publication.generation=1;publication.capture_revision=1;publication.profile_revision=1;status(p,CampaignReadStatus::Ready,"well-formed reset permits a different campaign lifetime");
    require(v1_calls==0,"V1 never queried while V2 is present, including every failure mode");
    p.bind(query_v1,throwing_v2);status(p,CampaignReadStatus::QueryFailed,"throwing V2 remains fail closed without V1");
    p.bind(query_v1,nullptr);require(p.poll(9)==CampaignReadStatus::Ready&&v1_calls==1&&p.observation().provenance==CampaignProvenance::Live&&p.observation().profile_revision==0,"V1-only provider remains usable without inventing durable profile revision");
    p.bind(nullptr,query_v2);publication=persisted;status(p,CampaignReadStatus::Ready,"V2-only service does not require V1 export");p.unbind();
    require(!p.bound()&&cleared(p.observation())&&p.status()==CampaignReadStatus::Unavailable,"unbind clears both pointers and all authority before DLL release");
#ifdef _WIN32
    loader_mock::exercise();
#endif
    std::printf("campaign_progress_v2: %u ABI, provenance, durable watermark, no-fallback, owned data, no-allocation and retained-loader checks passed (CPU only)\n",checks);
}
