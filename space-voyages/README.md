# Space Voyages

**0.9.0-preview.1** — free space flight for Ratchet & Clank (2002) on OpenRAC,
by noire342. Fly between the game's 18 destinations with Gemlik's controls,
original takeoff/landing, asteroid fields, ship weapons and Gemlik audio.
Campaign coordinates still determine where you can land; mandatory story
trips retain native travel.

**A client with the separate Space Voyages scene/audio bridge is required.**
Official SDK 1.42 does not supply that transport. Installing this mod on an
unmodified official client does not enable free flight. The reproducible
client patch targets [one exact revision](docs/OFFICIAL_SDK.md).

## Install

Import your own supported disc into a separate compatible OpenRAC profile.
Install the complete Windows x64 ZIP through **Mods → Add a mod** and enable
the game's Mods switch. Keep the entire package; copying only the DLL omits
the first-run extractor.

Leave **Scene assets folder / Cartella risorse** empty. The bundled extractor
reads your local game data without rewriting the source ISO/native exports,
then caches the generated models, textures and audio in the profile's per-mod
data folder. First launch may take several minutes; later launches reuse the
completed regional cache. No Python or separate editor install is needed for
the packaged Windows extractor.

The archive contains mod/extractor code and runtime notices, with no client,
disc image, extracted game artwork/audio, memory card or RAM capture. Generated
game resources stay on your PC. Follow the [mini guide IT/EN](docs/QUICKSTART.md)
for installation layout, controls and startup errors.

## Disc scope

| Profile | Identity | Scope |
| --- | --- | --- |
| `rac1/pal` | PAL v2.00, `SCES_509.16` / SCES-50916 | Native gameplay reference; enabled by the preview manifest |
| `rac1/ntsc` | NTSC-U v1.00, `SCUS_971.99` / SCUS-97199 | Explicit extraction/native binding profile; host checks do not certify native gameplay |

This preview enables PAL. NTSC-U extraction does not make an NTSC profile
playable with the PAL release. PAL v1, Japanese revisions and other programs
need their own integration and native tests. Windows x64 is the automatic
preparation target; Linux source builds do not imply a tested Linux runtime.

## Controls and ships

- Left stick/D-pad: steer; pull back to climb. Cross: boost.
- Square/L1: laser on Qwark's Shuttle or Blarg Fighter; Courier stays unarmed.
- Triangle: land when the unlocked-destination prompt appears.
- Select: original galaxy map; choose a destination to set/clear a waypoint.
- Start: ship/pause menu; Up/Down + Cross selects, Triangle/Start resumes.

Asteroids, contacts, damage, flames, weapons and direct pitch have separate
settings. Scene-local respawn grants no campaign rewards. Original game
Music/Effects controls and OpenRAC master volume apply. Italian/English text
uses public game-language/device-label services when available, with native
fallbacks. Canonical ship preference follows the normal per-save lifecycle.

The first-run cache prepares the three canonical ships. Garage/Original needs
its own compatible provider and validated resources; the extractor supplies
no live cockpit capture. Garage ownership/progress stays with that provider.

## Add ships or observe travel

The [new ship-provider API](docs/SHIP_PROVIDERS.md) supports selectable authored
meshes/textures, localized names, engine hardpoints, gates and selection events.
Try the [buildable C99 scout provider](examples/ship-provider). Each visual uses
an owned canonical base for physics, weapons and native landing; custom landed
actors and arbitrary native cutscene skeletons are outside this interface.

The existing [travel C API v1](docs/API.md) remains unchanged. SDK 1.42 exposes
both tables through mod services; exported query fallbacks remain available.
The mod targets public API 1.20 and guards optional newer calls. See
[SDK42.md](docs/SDK42.md) and [OFFICIAL_SDK.md](docs/OFFICIAL_SDK.md).

## Build

From this directory with the official SDK CMake package:

```powershell
cmake -S . -B build/space-voyages -A x64 -DOpenRACMod_DIR="<OpenRAC>/sdk/cmake"
cmake --build build/space-voyages --config Release
ctest --test-dir build/space-voyages -C Release --output-on-failure
```

CMake writes `build/space-voyages/package/space_voyages`; the complete archive
needs a separate [extractor packaging step](docs/OFFICIAL_SDK.md).
Build/host checks are separate from native gameplay, GPU output, physical audio
and frame pacing. [Validation](docs/VALIDATION.md) and
[receipts](docs/validation) apply to their named builds and scenarios.

Source: GPL-3.0-or-later. Public API headers and the scout example carry MIT notices.
