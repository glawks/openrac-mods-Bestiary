// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openrac/openrac_mod.h>
#include "space_voyages_bridge.h"
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <stdexcept>
#include <algorithm>
namespace spacevoyages {
#if OPENRAC_MOD_API_MINOR >= 20
inline bool public_core_compatible(const openrac_api* api)noexcept {
    constexpr auto required=offsetof(openrac_api,developer_menu_value)+sizeof(openrac_api::developer_menu_value);
    return api&&api->size>=required&&api->api_major==1&&api->api_minor>=20;
}
// A local C++ facade, never passed to the loader as an ABI table. Its base is
// the original public table; optional private transport lives outside it.
struct ClientApi final : openrac_api {
    std::uint32_t bridge_size=sizeof(space_voyages_bridge_v1);
    int (*transient_run)(openrac_mod* mod, const openrac_transient_source* source)=nullptr;
    void* (*transient_gl_proc)(const char* name)=nullptr;
    uint32_t (*transient_audio_create)(openrac_mod*, const openrac_transient_audio_pcm*)=nullptr;
    int (*transient_audio_release)(openrac_mod*, uint32_t clip)=nullptr;
    uint32_t (*transient_audio_play)(openrac_mod*, uint32_t clip, const openrac_transient_audio_params*)=nullptr;
    int (*transient_audio_set)(openrac_mod*, uint32_t voice, const openrac_transient_audio_params*)=nullptr;
    int (*transient_audio_stop)(openrac_mod*, uint32_t voice)=nullptr;
    int (*transient_audio_pause)(openrac_mod*, int paused)=nullptr;
    int (*transient_audio_playing)(openrac_mod*, uint32_t voice)=nullptr;
    int (*transient_audio_stats)(openrac_mod*, openrac_transient_audio_stats* out)=nullptr;
    int (*destination_lookup)(const char* manifest_id, openrac_destination* out)=nullptr;
    int (*destination_campaign)(int32_t native_level, openrac_destination* out)=nullptr;
    int (*destination_current)(openrac_destination_context* out)=nullptr;
    int (*destination_begin_departure)(openrac_mod*, const openrac_destination_departure*, uint64_t* ticket)=nullptr;
    int (*destination_prepare)(openrac_mod*, const openrac_destination_request*, uint64_t* token)=nullptr;
    int (*destination_commit)(openrac_mod*, uint64_t token)=nullptr;
    int (*destination_cancel)(openrac_mod*, uint64_t ticket_or_token)=nullptr;

    ClientApi():openrac_api{}{}
    // Stock-client construction. Presentation is implemented inside the mod
    // with public props/camera/audio calls; no host extension is queried.
    explicit ClientApi(const openrac_api& core):openrac_api{},bridge_size(0) {
        if(!public_core_compatible(&core))throw std::runtime_error("Incomplete public OpenRAC SDK interface");
        std::memcpy(static_cast<openrac_api*>(this),&core,std::min<std::size_t>(core.size,sizeof(openrac_api)));
    }
    ClientApi(const openrac_api& core,const space_voyages_bridge_v1& bridge) : openrac_api{},bridge_size(bridge.size) {
        if(!public_core_compatible(&core))throw std::runtime_error("Incomplete public OpenRAC SDK interface");
        if(bridge.size<sizeof bridge||bridge.abi!=SPACE_VOYAGES_BRIDGE_ABI)
            throw std::runtime_error("Incompatible Space Voyages scene transport");
        std::memcpy(static_cast<openrac_api*>(this),&core,std::min<std::size_t>(core.size,sizeof(openrac_api)));
        transient_run=bridge.transient_run;
        transient_gl_proc=bridge.transient_gl_proc;
        transient_audio_create=bridge.transient_audio_create;
        transient_audio_release=bridge.transient_audio_release;
        transient_audio_play=bridge.transient_audio_play;
        transient_audio_set=bridge.transient_audio_set;
        transient_audio_stop=bridge.transient_audio_stop;
        transient_audio_pause=bridge.transient_audio_pause;
        transient_audio_playing=bridge.transient_audio_playing;
        transient_audio_stats=bridge.transient_audio_stats;
        destination_lookup=bridge.destination_lookup;
        destination_campaign=bridge.destination_campaign;
        destination_current=bridge.destination_current;
        destination_begin_departure=bridge.destination_begin_departure;
        destination_prepare=bridge.destination_prepare;
        destination_commit=bridge.destination_commit;
        destination_cancel=bridge.destination_cancel;
    }
};
#else
using ClientApi=openrac_api;
#endif
inline bool has_scene_transport(const ClientApi* api)noexcept {
    if(!api)return false;
#if OPENRAC_MOD_API_MINOR < 20
    if(api->api_major!=1||api->api_minor!=17||api->size<offsetof(openrac_api,transient_audio_stats)+sizeof api->transient_audio_stats)return false;
#endif
    return api->transient_run&&api->transient_gl_proc&&api->transient_audio_create&&api->transient_audio_release&&
        api->transient_audio_play&&api->transient_audio_set&&api->transient_audio_stop&&api->transient_audio_pause&&
        api->transient_audio_playing&&api->transient_audio_stats;
}
}
