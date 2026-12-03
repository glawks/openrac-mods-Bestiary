// SPDX-License-Identifier: MIT
#pragma once
#include <openrac/openrac_mod.h>
#ifdef __cplusplus
extern "C" {
#endif
// Private, independently versioned transport. Never appended to openrac_api.
// The public SDK table stays byte-for-byte upstream-compatible.
#if OPENRAC_MOD_API_MINOR >= 20
typedef struct openrac_transient_source {
    uint32_t size;
    void* user;
    int (*tick)(void* user, float seconds, uint16_t held, const uint8_t analog[4]);
    void (*draw)(void* user, int width, int height);
    void (*closing)(void* user);
    /* Since1.12, optional: render between fixed ticks. alpha blends the owner's previous and
     * current tick snapshots(0..1); first state and Original/Uncapped drawing use1. */
    void (*draw_interpolated)(void* user, int width, int height, float alpha);
} openrac_transient_source;

/* Since1.13: PCM owned by the current temporary scene. Create copies signed16
 * interleaved samples (mono/stereo,8000..96000Hz). frames counts channel frames,
 * not individual samples. At most16 clips,64 voices,256MiB total;600s per clip.
 * No native overlay, game-memory write or separate sound device is involved. */
typedef struct openrac_transient_audio_pcm {
    uint32_t size;
    uint32_t sample_rate;
    uint32_t channels;
    const int16_t* samples;
    uint64_t frames;
    uint64_t loop_begin_frame;
    uint64_t loop_end_frame; /*exclusive;0 means frames. Intro[0,begin) plays once. */
} openrac_transient_audio_pcm;
enum {
    OPENRAC_TRANSIENT_AUDIO_LOOP = 1,
    OPENRAC_TRANSIENT_AUDIO_PAUSED = 2,
    OPENRAC_TRANSIENT_AUDIO_EFFECTS = 0,
    OPENRAC_TRANSIENT_AUDIO_MUSIC = 1
};
typedef struct openrac_transient_audio_params {
    uint32_t size;
    uint32_t flags; /* LOOP/PAUSED only */
    uint32_t group; /* EFFECTS or MUSIC, the game's existing volume groups */
    float gain;    /*0..4,1=original PCM gain */
    float pitch;   /*.25..4,1=original sample rate */
    float pan;     /*-1left..0center..1right, centered stereo preserved */
} openrac_transient_audio_params;
typedef struct openrac_transient_audio_stats {
    uint32_t size;
    uint32_t clips, voices, paused;
    uint64_t rendered_frames, nonzero_frames;
    float peak; /*0..1, mixed PCM after native groups BEFORE global output gain */
} openrac_transient_audio_stats;

/* Since1.14: an installed destination is distinct from its native template.
 * Handles are opaque and valid only with their registry_generation. They are
 * never menu rows, save IDs, guest levels or logical-world authentication. */
#define OPENRAC_DESTINATION_CAMPAIGN 1u
#define OPENRAC_DESTINATION_ADDED 2u
typedef struct openrac_destination {
    uint32_t size, kind;
    uint64_t handle, registry_generation;
    int32_t native_level;
    uint32_t reserved;
    char manifest_id[128]; /* empty for an original campaign destination */
    char name[128];
} openrac_destination;
typedef struct openrac_destination_context {
    uint32_t size, native_generation;
    uint64_t handoff_id; /*0 outside the native continuation after take-off */
    openrac_destination origin;
} openrac_destination_context;
typedef struct openrac_destination_departure {
    uint32_t size, native_generation;
    uint64_t registry_generation, origin_handle, nonce;
} openrac_destination_departure;
typedef struct openrac_destination_request {
    uint32_t size, native_generation;
    uint64_t registry_generation, origin_handle, target_handle, handoff_id, nonce;
} openrac_destination_request;

#endif
#define SPACE_VOYAGES_BRIDGE_ABI 1u
struct space_voyages_bridge_v1 {
    uint32_t size, abi;
    int (*transient_run)(openrac_mod* mod, const openrac_transient_source* source);
    void* (*transient_gl_proc)(const char* name);
    uint32_t (*transient_audio_create)(openrac_mod*, const openrac_transient_audio_pcm*);
    int (*transient_audio_release)(openrac_mod*, uint32_t clip);
    uint32_t (*transient_audio_play)(openrac_mod*, uint32_t clip, const openrac_transient_audio_params*);
    int (*transient_audio_set)(openrac_mod*, uint32_t voice, const openrac_transient_audio_params*);
    int (*transient_audio_stop)(openrac_mod*, uint32_t voice);
    int (*transient_audio_pause)(openrac_mod*, int paused);
    int (*transient_audio_playing)(openrac_mod*, uint32_t voice);
    int (*transient_audio_stats)(openrac_mod*, openrac_transient_audio_stats* out);
    int (*destination_lookup)(const char* manifest_id, openrac_destination* out);
    int (*destination_campaign)(int32_t native_level, openrac_destination* out);
    int (*destination_current)(openrac_destination_context* out);
    int (*destination_begin_departure)(openrac_mod*, const openrac_destination_departure*, uint64_t* ticket);
    int (*destination_prepare)(openrac_mod*, const openrac_destination_request*, uint64_t* token);
    int (*destination_commit)(openrac_mod*, uint64_t token);
    int (*destination_cancel)(openrac_mod*, uint64_t ticket_or_token);
};
typedef const struct space_voyages_bridge_v1* (*space_voyages_bridge_query_fn)(uint32_t abi);
#ifdef __cplusplus
}
#endif
