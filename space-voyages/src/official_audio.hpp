// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openrac/openrac_mod.h>
#include "scene_audio.hpp"
#include <array>
#include <cstdint>
#include <string>

namespace spacevoyages {
struct OfficialAudioFile {
    std::string path; // SDK mod-relative/pack: WAV; optional intro then loop file
    std::string loop_path;
};
struct OfficialMusicSource {
    // Verified PAL Gemlik level-13 header's tracks 2/3, absolute ISO sectors.
    // The generator already validates the disc and VAG identities.
    std::uint32_t intro_sector{},loop_sector{};
};
class OfficialAudio final {
public:
    OfficialAudio(const openrac_api*,openrac_mod*)noexcept;
    ~OfficialAudio(){close();}
    void configure(const SceneAudioAssets&,std::array<OfficialAudioFile,scene_audio_clip_count>,OfficialMusicSource);
    SceneAudioBackend backend()noexcept;
    bool supported()const noexcept;
    bool native_music_supported()noexcept;
    bool native_music_active()const noexcept{return music_active_;}
    // Called while the source level still exists, before native travel/rollback.
    void close()noexcept;
private:
    using MusicStart=void(*)(int,int,int);using Step=void(*)();using Pause=void(*)(int);
    struct Clip {int intro=-1,loop=-1;};
    struct Voice {std::uint32_t token{},native{};std::size_t clip{};SceneAudioParams parameters{};bool intro{};};
    const openrac_api* api_{};openrac_mod* mod_{};const SceneAudioAssets* assets_{};
    std::array<OfficialAudioFile,scene_audio_clip_count> files_{};
    std::array<Clip,scene_audio_clip_count> clips_{};std::array<Voice,32> voices_{};
    OfficialMusicSource source_{};std::uint32_t next_voice_=1;
    bool paused_{},music_active_{};int music_level_=-1,previous_track_=-1,previous_flags_{},previous_volume_{};
    std::uint32_t table_{},record_{},previous_intro_{},previous_loop_{};
    MusicStart music_start_{};Step music_stop_{},music_unpause_{};Pause music_pause_{};
    std::uint32_t create(const SceneAudioPcmView&);
    std::uint32_t play(std::uint32_t,const SceneAudioParams&);
    int set(std::uint32_t,const SceneAudioParams&);
    int stop(std::uint32_t);
    int playing(std::uint32_t);
    int pause(bool);
    bool start_music();void stop_music()noexcept;
    bool apply(Voice&);
    Voice* find(std::uint32_t)noexcept;
};
}
