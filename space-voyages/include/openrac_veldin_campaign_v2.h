/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPENRAC_VELDIN_CAMPAIGN_V2_H
#define OPENRAC_VELDIN_CAMPAIGN_V2_H
#include "openrac_veldin_campaign_v1.h"
#ifdef __cplusplus
extern "C" {
#endif
#define VELDIN_CAMPAIGN_API_V2 2u
#define VELDIN_CAMPAIGN_SOURCE_LIVE 1u
#define VELDIN_CAMPAIGN_SOURCE_PERSISTED 2u

typedef struct veldin_campaign_snapshot_v2 {
    uint32_t size;
    uint32_t version;
    uint32_t flags;
    uint32_t generation;
    uint64_t capture_revision;
    uint32_t source_generation;
    int32_t source_native_level;
    uint8_t coordinates[19];
    uint8_t visits[19];
    uint8_t reserved[2];
    char region[8];
    uint32_t provenance;
    uint32_t reserved_v2;
    uint64_t profile_revision;
} veldin_campaign_snapshot_v2;

/* Resolve "veldin_garage_query_campaign_v2" from the loaded plugin.
 * READY binds complete canonical PAL validation to a committed profile.
 * LIVE has a positive source_generation in this process. PERSISTED has
 * source_generation=0: a previous process's load ID is never reused.
 * generation still identifies the current, positively classified native load.
 * profile_revision and capture_revision identify the durable profile/capture.
 * Invalid buffers return0 untouched; queries never call the game or do I/O.
 * The separate v1 service remains unready for persisted-only provenance.
 */
typedef int (*veldin_garage_query_campaign_v2_fn)(veldin_campaign_snapshot_v2*, uint32_t);
#ifdef __cplusplus
}
#endif
#endif
