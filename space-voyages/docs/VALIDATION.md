# Validation — 0.9.0-preview.1

The [2026-12-03 receipt](validation/sdk42-2026-12-03.json) identifies the exact
builds, inputs and scope. No extracted game resource, screenshot, save or native
client is included in that receipt or the release archives.

## Current checks

- Public SDK 1.42: **44/44 C++ suites passed**, including locally prepared PAL
  and NTSC packs. Public SDK 1.20: **42/42 passed**. After the final allocation-free
  pause-navigation refinement, all nine affected suites passed again.
- Optional SDK services: guarded builds/tests with private 17 and public 20/31/42.
  The private 17 table is never treated as a public optional prefix.
- The C99 ship provider compiles with warnings treated as errors. Guard-page
  tests cover truncated SDK tables, public31 fallback and missing callbacks.
- Extraction succeeded from an owned PAL ISO, a standalone frozen NTSC ISO run,
  and installed PAL data/exports. Each produced 48 meshes, 18 destinations, three
  canonical ships and 13 Gemlik audio roles. The cache inventory has 241 entries.

## Native PAL cases

Three isolated, no-card cases completed with exit 0 on the private-bridge
public 1.31 client, using a DLL built against public 1.42:

1. Empty-cache first launch: the bundled child extractor generated resources,
   then boarding confirmation, flight, native Purple selection and arrival on
   Novalis completed. This bootstrap artifact preceded the final pause-cursor
   allocation refinement; both hashes are recorded.
2. Release DLL plus the authored scout provider: its native-menu entry selected
   the blue custom hull and two exhaust mounts in actual Vulkan output. Native
   landing kept the Green carrier, as the provider API specifies.
3. Release DLL with an existing automatic cache and no extractor in the test
   package: checksum/format validation reused the cache. Holding/releasing
   Triangle canceled boarding and returned to the origin without free flight.

The first two cases exercised Kerwan to Novalis in Italian 16:10 and English 16:9;
boarding cancellation used Italian 4:3. A native cutscene after landing remains
part of the game's story. These are functional scenarios, not every campaign
state, destination, input combination or audiovisual frame.

Flight equations, inputs, camera math, galaxy catalog and asteroid layout match
the production source baseline byte-for-byte; hashes are in the receipt.
Original settings/cards were not used or changed. GPU pipeline caches are normal
client caches, not campaign progress.

## Limits and historical evidence

The release manifest enables PAL only. NTSC extraction and host tests do not
certify NTSC native gameplay. Mixer initialization/logs do not certify physical
audio listening. Uncapped functional tests are not a new frame-pacing benchmark.
The current native fixtures do not prove a persistent save round trip or the
optional Garage/Original ship.

The [2026-11-22 receipt](validation/official-sdk-2026-11-22.json) records the
previous public-SDK migration, per-save and native-map evidence for its own
artifact hashes. Earlier privateSDK 1.14 results and source remain in the
[0.8.0 tag](https://github.com/noire342/openrac-mods/tree/space-voyages-v0.8.0/space-voyages).
They are not reassigned to this preview. The reproducible scene bridge remains
[separate from the public SDK](OFFICIAL_SDK.md); unmodified stock clients cannot
run the scene.
