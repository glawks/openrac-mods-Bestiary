// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Exact provider-owned C ABIs copied from Veldin Home include/.
// V1 SHA256 3a52d3860907e886310879cac90a4d0400081af105909e5d2b78762bf0627ae5.
// V2 SHA256 7b394033cb0216f7bfd9803af5bc6cd6b8b141ca70f3cf85c1e1aeb555149daa.
#include "../include/openrac_veldin_campaign_v2.h"
#include <array>
#include <cstdint>

namespace spacevoyages {
inline constexpr const char* campaign_query_export="veldin_garage_query_campaign_v1";
inline constexpr const char* campaign_query_v2_export="veldin_garage_query_campaign_v2";
enum class CampaignRegion {Pal,Ntsc,Unknown};
enum class CampaignProvenance : std::uint32_t {
    Unknown=0,Live=VELDIN_CAMPAIGN_SOURCE_LIVE,Persisted=VELDIN_CAMPAIGN_SOURCE_PERSISTED
};
struct CampaignObservation {
    bool ready{},active{},travelling{};
    std::uint32_t generation{},source_generation{};
    std::uint64_t capture_revision{};
    CampaignProvenance provenance=CampaignProvenance::Unknown;
    // V1 has no durable profile revision. Zero means unavailable; never infer
    // one from capture_revision or the current native generation.
    std::uint64_t profile_revision{};
    std::int32_t source_native_level=-1;
    std::array<bool,VELDIN_CAMPAIGN_PLANETS_V1> coordinates{};
    // Native state bytes, not booleans. Values2..255 are valid.
    std::array<std::uint8_t,VELDIN_CAMPAIGN_PLANETS_V1> visits{};
};
enum class CampaignReadStatus {
    Unavailable,QueryFailed,InvalidSnapshot,WrongRegion,StaleGeneration,
    StaleRevision,StaleSourceGeneration,InconsistentRevision,NotReady,Inactive,Ready,
    StaleProfileRevision
};
// Only canonical PAL data is accepted. No native RAM is read or retained.
CampaignReadStatus decode_campaign_snapshot(const veldin_campaign_snapshot_v1&,
    CampaignRegion,std::uint32_t expected_generation,CampaignObservation&) noexcept;
CampaignReadStatus decode_campaign_snapshot(const veldin_campaign_snapshot_v2&,
    CampaignRegion,std::uint32_t expected_generation,CampaignObservation&) noexcept;

// The caller retains the provider DLL lifetime. Observations are owned copies,
// usable only while READY+ACTIVE in the current native load. Explicit UNREADY
// or rebinding starts a fresh capture lifetime.
class CampaignProgress final {
public:
    explicit CampaignProgress(CampaignRegion region=CampaignRegion::Pal) noexcept:region_(region){}
    void bind(veldin_garage_query_campaign_v1_fn) noexcept;
    // V2 presence selects this ABI for the lifetime. A failed/invalid/unready
    // V2 publication never downgrades to a supplied legacy pointer.
    void bind(veldin_garage_query_campaign_v1_fn,veldin_garage_query_campaign_v2_fn) noexcept;
    void unbind() noexcept;
    CampaignReadStatus poll(std::uint32_t expected_generation) noexcept;
    CampaignReadStatus status()const noexcept{return status_;}
    bool bound()const noexcept{return query_v2_!=nullptr||query_v1_!=nullptr;}
    const CampaignObservation& observation()const noexcept{return observation_;}
    bool copy_coordinates(std::array<bool,VELDIN_CAMPAIGN_PLANETS_V1>&)const noexcept;
    bool copy_visits(std::array<std::uint8_t,VELDIN_CAMPAIGN_PLANETS_V1>&)const noexcept;
private:
    CampaignRegion region_;
    veldin_garage_query_campaign_v1_fn query_v1_{};
    veldin_garage_query_campaign_v2_fn query_v2_{};
    CampaignObservation observation_{},last_seen_{};
    CampaignReadStatus status_=CampaignReadStatus::Unavailable;
    bool have_capture_{};
    std::uint32_t last_live_source_generation_{};
    std::int32_t last_live_source_native_level_=-1;
    void reset_capture() noexcept;
};
}
