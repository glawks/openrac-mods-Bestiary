// SPDX-License-Identifier: GPL-3.0-or-later
#include "campaign_progress.hpp"
#include <cstddef>
#include <cstring>
#include <type_traits>

namespace spacevoyages {
static_assert(sizeof(veldin_campaign_snapshot_v1)==80,"canonical campaign v1 ABI");
static_assert(offsetof(veldin_campaign_snapshot_v1,capture_revision)==16&&
    offsetof(veldin_campaign_snapshot_v1,source_generation)==24&&
    offsetof(veldin_campaign_snapshot_v1,source_native_level)==28&&
    offsetof(veldin_campaign_snapshot_v1,coordinates)==32&&
    offsetof(veldin_campaign_snapshot_v1,visits)==51&&
    offsetof(veldin_campaign_snapshot_v1,reserved)==70&&
    offsetof(veldin_campaign_snapshot_v1,region)==72,"campaign v1 fixed offsets");
static_assert(sizeof(veldin_campaign_snapshot_v2)==96,"canonical campaign v2 ABI");
static_assert(offsetof(veldin_campaign_snapshot_v2,capture_revision)==16&&
    offsetof(veldin_campaign_snapshot_v2,source_generation)==24&&
    offsetof(veldin_campaign_snapshot_v2,source_native_level)==28&&
    offsetof(veldin_campaign_snapshot_v2,coordinates)==32&&
    offsetof(veldin_campaign_snapshot_v2,visits)==51&&
    offsetof(veldin_campaign_snapshot_v2,reserved)==70&&
    offsetof(veldin_campaign_snapshot_v2,region)==72&&
    offsetof(veldin_campaign_snapshot_v2,provenance)==80&&
    offsetof(veldin_campaign_snapshot_v2,reserved_v2)==84&&
    offsetof(veldin_campaign_snapshot_v2,profile_revision)==88,"campaign v2 fixed offsets");
static_assert(std::is_standard_layout<veldin_campaign_snapshot_v1>::value&&
    std::is_trivially_copyable<veldin_campaign_snapshot_v1>::value&&
    std::is_standard_layout<veldin_campaign_snapshot_v2>::value&&
    std::is_trivially_copyable<veldin_campaign_snapshot_v2>::value,"campaign C PODs");
namespace {
bool same_capture(const CampaignObservation& a,const CampaignObservation& b) noexcept {
    return a.provenance==b.provenance&&a.source_generation==b.source_generation&&
        a.source_native_level==b.source_native_level&&a.coordinates==b.coordinates&&a.visits==b.visits;
}
template<class Array>bool all_zero(const Array& bytes) noexcept {
    for(const auto byte:bytes)if(byte)return false;
    return true;
}
// Instantiate using the real ABI type. Shared named prefix fields never alias
// a96-byte V2 object as an80-byte V1 or acquire fabricated extension values.
template<class Snapshot>CampaignReadStatus decode_common(const Snapshot& input,
    CampaignRegion region,std::uint32_t expected_generation,CampaignProvenance provenance,
    std::uint64_t profile_revision,CampaignObservation& output) noexcept {
    constexpr std::uint32_t flags=VELDIN_CAMPAIGN_READY|VELDIN_CAMPAIGN_ACTIVE|VELDIN_CAMPAIGN_TRAVELLING;
    if((input.flags&~flags)||!all_zero(input.reserved))return CampaignReadStatus::InvalidSnapshot;
    if(!(input.flags&VELDIN_CAMPAIGN_READY)){
        if(input.flags||input.generation||input.capture_revision||input.source_generation||
            input.source_native_level!=-1||!all_zero(input.coordinates)||!all_zero(input.visits)||
            !all_zero(input.region))return CampaignReadStatus::InvalidSnapshot;
        return CampaignReadStatus::NotReady;
    }
    if(region!=CampaignRegion::Pal||std::memcmp(input.region,"pal",4)!=0)
        return CampaignReadStatus::WrongRegion;
    if(!input.generation||!input.capture_revision||
        (provenance==CampaignProvenance::Live?!input.source_generation:input.source_generation!=0)||
        input.source_generation>input.generation||input.source_native_level<0||
        input.source_native_level>=int(VELDIN_CAMPAIGN_PLANETS_V1))return CampaignReadStatus::InvalidSnapshot;
    if(!expected_generation||input.generation!=expected_generation)return CampaignReadStatus::StaleGeneration;
    for(const auto coordinate:input.coordinates)if(coordinate>1)return CampaignReadStatus::InvalidSnapshot;
    CampaignObservation next{};next.ready=true;
    next.active=(input.flags&VELDIN_CAMPAIGN_ACTIVE)!=0;
    next.travelling=(input.flags&VELDIN_CAMPAIGN_TRAVELLING)!=0;
    next.generation=input.generation;next.source_generation=input.source_generation;
    next.capture_revision=input.capture_revision;next.source_native_level=input.source_native_level;
    next.provenance=provenance;next.profile_revision=profile_revision;
    for(std::size_t i=0;i<next.coordinates.size();++i){
        next.coordinates[i]=input.coordinates[i]!=0;next.visits[i]=input.visits[i];
    }
    output=next;return CampaignReadStatus::Ready;
}
}
CampaignReadStatus decode_campaign_snapshot(const veldin_campaign_snapshot_v1& input,
    CampaignRegion region,std::uint32_t expected_generation,CampaignObservation& output) noexcept {
    output={};
    if(input.size!=sizeof input||input.version!=VELDIN_CAMPAIGN_API_V1)return CampaignReadStatus::InvalidSnapshot;
    // Legacy V1 describes a live in-process source but has no profile revision.
    return decode_common(input,region,expected_generation,CampaignProvenance::Live,0,output);
}
CampaignReadStatus decode_campaign_snapshot(const veldin_campaign_snapshot_v2& input,
    CampaignRegion region,std::uint32_t expected_generation,CampaignObservation& output) noexcept {
    output={};
    if(input.size!=sizeof input||input.version!=VELDIN_CAMPAIGN_API_V2||input.reserved_v2)
        return CampaignReadStatus::InvalidSnapshot;
    if(input.flags&VELDIN_CAMPAIGN_READY){
        if(!input.profile_revision||(input.provenance!=VELDIN_CAMPAIGN_SOURCE_LIVE&&
            input.provenance!=VELDIN_CAMPAIGN_SOURCE_PERSISTED))return CampaignReadStatus::InvalidSnapshot;
    }else if(input.profile_revision||input.provenance)return CampaignReadStatus::InvalidSnapshot;
    return decode_common(input,region,expected_generation,static_cast<CampaignProvenance>(input.provenance),input.profile_revision,output);
}
void CampaignProgress::bind(veldin_garage_query_campaign_v1_fn query) noexcept {
    bind(query,nullptr);
}
void CampaignProgress::bind(veldin_garage_query_campaign_v1_fn query_v1,veldin_garage_query_campaign_v2_fn query_v2) noexcept {
    unbind();query_v1_=query_v1;query_v2_=query_v2;
}
void CampaignProgress::reset_capture() noexcept {
    last_seen_={};have_capture_=false;last_live_source_generation_=0;last_live_source_native_level_=-1;
}
void CampaignProgress::unbind() noexcept {
    query_v1_=nullptr;query_v2_=nullptr;observation_={};reset_capture();
    status_=CampaignReadStatus::Unavailable;
}
CampaignReadStatus CampaignProgress::poll(std::uint32_t expected_generation) noexcept {
    observation_={};
    if(!bound())return status_=CampaignReadStatus::Unavailable;
    CampaignObservation next{};CampaignReadStatus decoded{};
    try{
        if(query_v2_){
            veldin_campaign_snapshot_v2 raw{};
            if(query_v2_(&raw,sizeof raw)!=1)return status_=CampaignReadStatus::QueryFailed;
            decoded=decode_campaign_snapshot(raw,region_,expected_generation,next);
        }else{
            veldin_campaign_snapshot_v1 raw{};
            if(query_v1_(&raw,sizeof raw)!=1)return status_=CampaignReadStatus::QueryFailed;
            decoded=decode_campaign_snapshot(raw,region_,expected_generation,next);
        }
    }catch(...){return status_=CampaignReadStatus::QueryFailed;}
    if(decoded==CampaignReadStatus::NotReady){reset_capture();return status_=decoded;}
    if(decoded!=CampaignReadStatus::Ready)return status_=decoded;
    if(have_capture_){
        if(next.generation<last_seen_.generation)return status_=CampaignReadStatus::StaleGeneration;
        if(next.capture_revision<last_seen_.capture_revision)return status_=CampaignReadStatus::StaleRevision;
        if(next.profile_revision<last_seen_.profile_revision)return status_=CampaignReadStatus::StaleProfileRevision;
        if(next.capture_revision==last_seen_.capture_revision&&!same_capture(next,last_seen_))
            return status_=CampaignReadStatus::InconsistentRevision;
    }
    if(next.provenance==CampaignProvenance::Live&&last_live_source_generation_){
        if(next.source_generation<last_live_source_generation_)return status_=CampaignReadStatus::StaleSourceGeneration;
        // PERSISTED source0 is never a native source-world identity.
        if(next.source_generation==last_live_source_generation_&&
            next.source_native_level!=last_live_source_native_level_)return status_=CampaignReadStatus::InconsistentRevision;
    }
    last_seen_=next;have_capture_=true;
    if(next.provenance==CampaignProvenance::Live){
        last_live_source_generation_=next.source_generation;last_live_source_native_level_=next.source_native_level;
    }
    if(!next.active)return status_=CampaignReadStatus::Inactive;
    observation_=next;return status_=CampaignReadStatus::Ready;
}
bool CampaignProgress::copy_coordinates(std::array<bool,VELDIN_CAMPAIGN_PLANETS_V1>& output)const noexcept {
    output={};if(status_!=CampaignReadStatus::Ready)return false;
    output=observation_.coordinates;return true;
}
bool CampaignProgress::copy_visits(std::array<std::uint8_t,VELDIN_CAMPAIGN_PLANETS_V1>& output)const noexcept {
    output={};if(status_!=CampaignReadStatus::Ready)return false;
    output=observation_.visits;return true;
}
}
