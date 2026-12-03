/* SPDX-License-Identifier: MIT */
#ifndef OPENRAC_SPACE_VOYAGES_SHIPS_H
#define OPENRAC_SPACE_VOYAGES_SHIPS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SPACE_VOYAGES_SHIPS_SERVICE_NAME "space-voyages/ships"
#define SPACE_VOYAGES_SHIPS_API_VERSION 1u
#define SPACE_VOYAGES_CUSTOM_SHIPS_MAX 8u
#define SPACE_VOYAGES_SHIP_MESHES_MAX 8u
#define SPACE_VOYAGES_SHIP_MOUNTS_MAX 16u
/* This independent ABI supplements space_voyages_api_v1; it never changes it.
 * Call on the game thread. No exceptions may cross callbacks or this table.
 * A provider MUST unregister successfully before unloading its callback code.
 * Registration deep copies strings, vertices, indices, textures and mounts.
 * Callback functions/user remain borrowed until successful unregister. */
enum space_voyages_ship_result {
 SPACE_VOYAGES_SHIP_OK=1, SPACE_VOYAGES_SHIP_INVALID=-1,
 SPACE_VOYAGES_SHIP_DUPLICATE=-2, SPACE_VOYAGES_SHIP_CAPACITY=-3,
 SPACE_VOYAGES_SHIP_BUSY=-4, SPACE_VOYAGES_SHIP_NOT_FOUND=-5,
 SPACE_VOYAGES_SHIP_UNAVAILABLE=-6
};
enum space_voyages_ship_base {
 SPACE_VOYAGES_SHIP_ORIGINAL=0, SPACE_VOYAGES_SHIP_GREEN=1,
 SPACE_VOYAGES_SHIP_RED=2, SPACE_VOYAGES_SHIP_PURPLE=3
};
enum space_voyages_ship_event_kind {
 SPACE_VOYAGES_SHIP_SELECTED=1, SPACE_VOYAGES_SHIP_DESELECTED=2,
 SPACE_VOYAGES_SHIP_GATE_CLOSED=3
};
typedef struct space_voyages_ship_vertex_v1 {
 float position[3],normal[3],uv[2]; /* local +X forward, +Z up; world units */
} space_voyages_ship_vertex_v1;
typedef struct space_voyages_ship_mesh_v1 {
 uint32_t size;
 const space_voyages_ship_vertex_v1* vertices;
 uint32_t vertex_count;
 const uint32_t* indices; uint32_t index_count; /* triangle list */
 const uint8_t* rgba; uint32_t width,height; /* tightly packed RGBA8 */
 uint32_t alpha_mode; /* 0 opaque, 1 mask, 2 straight-alpha blend */
 float alpha_cutoff; /* 0..1; used by mask mode */
} space_voyages_ship_mesh_v1;
typedef struct space_voyages_ship_mount_v1 {
 float position[3],direction[3],radius,length;
} space_voyages_ship_mount_v1;
typedef struct space_voyages_ship_context_v1 {
 uint32_t size,phase,owned_base_mask,current_base,current_token;
 int32_t origin,destination;
} space_voyages_ship_context_v1;
typedef int (*space_voyages_ship_available_v1)(void*,const space_voyages_ship_context_v1*);
typedef int (*space_voyages_ship_select_v1)(void*,const space_voyages_ship_context_v1*);
typedef void (*space_voyages_ship_event_v1)(void*,uint32_t event,const space_voyages_ship_context_v1*);
typedef struct space_voyages_ship_definition_v1 {
 uint32_t size;
 const char* id; /* unique lowercase namespaced ID, e.g. mymod.scout; max 63 */
 const char* name_en; const char* name_it; /* printable ASCII, 1..40 bytes */
 uint32_t base_identity; /* canonical ownership, physics, weapons and landing */
 const space_voyages_ship_mesh_v1* meshes; uint32_t mesh_count;
 const space_voyages_ship_mount_v1* mounts; uint32_t mount_count;
 float exhaust_color[4]; /* each channel 0..2; no mounts means no exhaust */
 void* user;
 space_voyages_ship_available_v1 available; /* optional; may only restrict */
 space_voyages_ship_select_v1 before_select; /* optional veto; nonzero accepts */
 space_voyages_ship_event_v1 event; /* optional, after state changes */
} space_voyages_ship_definition_v1;
typedef struct space_voyages_ship_selection_v1 {
 uint32_t size,base_identity,token; /* token 0 denotes the canonical model */
} space_voyages_ship_selection_v1;
typedef struct space_voyages_ships_api_v1 {
 uint32_t size,version;
 int (*register_ship)(const space_voyages_ship_definition_v1*,uint32_t* token);
 int (*unregister_ship)(uint32_t token);
 int (*select_ship)(uint32_t token); /* current freeflight only; 0 restores base */
 int (*get_selection)(space_voyages_ship_selection_v1*);
} space_voyages_ships_api_v1;
typedef const space_voyages_ships_api_v1* (*space_voyages_ships_query_fn)(uint32_t version);
#ifdef __cplusplus
}
#endif
#endif
