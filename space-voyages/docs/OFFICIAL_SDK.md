# Official SDK and private scene bridge

Space Voyages **0.9.0-preview.1** targets the public OpenRAC API **1.20**
baseline. Building with official SDK 1.42 enables optional public services
when the running host supports them. It does **not** remove the separate
scene/audio bridge requirement: stock SDK 1.42 still has no equivalent of the
exclusive temporary scene and audio transport used here.

## Reproducible client prerequisite

The supplied integration patch targets exactly:

| Input | Value |
| --- | --- |
| OpenRAC commit | `b74a17989d3b8fe79474c23aee4f9d896fa35f6e` |
| Client / public interface | 1.1.1 / 1.31 |
| Private transport ABI | 1, queried independently from the public SDK |
| Patch metadata | [tools/official-client/source.json](../tools/official-client/source.json) |

Use a separate source checkout at that exact commit. From this mod directory:

```powershell
python tools/official-client/prepare_client.py "<OpenRAC-checkout>" --check
python tools/official-client/prepare_client.py "<OpenRAC-checkout>" --apply
```

The script verifies the patch hash/revision and refuses an incompatible
checkout. It neither fetches nor switches/reset branches. Build
`openrac-rac1-pal` following that checkout's `port/README.md` and CMake presets;
the checkout's decompilation/build inputs and your own game data remain required.
The patch is a source integration aid, not a bundled client or an installer.
It is not a patch for an arbitrary newer SDK 1.42 checkout. Generated NTSC hook
rows and regional extraction do not establish native NTSC travel proof.

The executable exports `openrac_space_voyages_bridge_query_v1`. The mod checks
its independent descriptor before borrowing scene/audio callbacks. No private
fields are appended to or aliased into `openrac_api`. Missing/incompatible
transport or required native hooks rejects the mod, leaving native travel.
The former private SDK 1.17 table is a different ABI; never mix its DLL/client
with the public-SDK build. Current source retains that mode for regression
comparison, without distributing the obsolete private SDK.

The transport suspends the native loop for an exclusive synchronous scene,
keeps its final frame during handoff, and releases scene GPU/audio resources
before native world processing resumes. Vulkan draws declare their graph
resources; `vulkan_queue: true` requests game-thread rendering. This does not
claim the upstream render worker's performance benefit. Input, native menus,
save lifecycle, volume groups and sound device remain owned by OpenRAC.

## Optional public capabilities

Every optional call checks runtime major/minor, reported table size and
function pointer before access. Short host tables are copied into a
zero-initialized local facade, so newer header tails are not read on old hosts.

| Public capability | Available since | Runtime fallback |
| --- | --- | --- |
| Per-save mod data | 1.16, within this mod's 1.20 baseline | Retain native ownership if the service is unavailable |
| Composed `hook_entry` lookup | 1.21 | Existing region-specific function lookup |
| Device `button_label` | 1.31 | Existing native button labels |
| Read-only `game_data_dir` | 1.33 | Preserve the profile's `--data` argument for local extraction |
| `game_language` | 1.35 | Existing native disc-language read |
| `on_mods_loaded`, service publication/discovery | 1.42 | Separate exported travel/ship queries |

SDK language `it` selects Italian; other recognized languages use the mod's
English text. No game-language override or additional translation is introduced.
`reads_games: ["rac1"]` declares the local game-data read. New service names
are `space-voyages/travel` and `space-voyages/ships`; immutable tables are
published during load and discovered after mods finish loading. See
[SDK42.md](SDK42.md) for adapter guards and [API.md](API.md) for consumers.

Canonical ship preference remains a versioned 12-byte payload in OpenRAC's
ordinary `.moddata` sidecar, written with the normal game-save lifecycle.
It stores stable canonical identity and observed ownership, not a space
position or pointers. Unknown/malformed future data is left unwritten.
New story acquisitions restore the physically boarded ship as the default;
an optional garage provider owns its own selection. The new custom ship API
does not change this payload or the old travel v1 ABI.

## Build the mod and complete Windows package

Use the official SDK CMake package. SDK 1.42 headers enable all optional adapters;
the resulting public manifest keeps API 1.20 as its minimum:

```powershell
cmake -S . -B build/space-voyages -A x64 -DOpenRACMod_DIR="<OpenRAC>/sdk/cmake"
cmake --build build/space-voyages --config Release
ctest --test-dir build/space-voyages -C Release --output-on-failure
```

The output under `build/space-voyages/package/space_voyages` contains the mod.
The complete Windows release also needs the self-contained local extractor;
a plain CMake mod build does not produce it automatically. In a separate
Python build environment, install the pinned build-only dependencies and run:

```powershell
python -m pip install -r tools/requirements-assets-build.txt
python tools/freeze_assets.py --out "build/extractor" --work "build/extractor-work"
```

This builds the offline native audio helper and freezes the extractor with its
required code/runtime libraries. It reads no game installation during packaging.
Build the complete archives with this project's explicit code-only packager:

```powershell
python tools/package_release.py --build-package build/space-voyages/package/space_voyages --helper-dir build/extractor --out dist/space-voyages
```

The output directory must be new. It receives the installable Windows ZIP,
corresponding source ZIP, release audit and SHA-256 checksums. This step includes
the extractor, dependency/license notices and matching source; the SDK's ordinary
mod-only archive packager does not include that complete bundle.
Keep generated executables and player-derived caches out of the source tree.
The source/complete archive carries no client executable, disc image, extracted
game artwork/audio, memory card or RAM capture.

At runtime the helper reads your supported owned disc, prepares all 18
destinations and the three canonical ships, then atomically publishes a
verified regional cache. PAL v2.00 (`SCES_509.16`) and NTSC-U v1.00
(`SCUS_971.99`) have explicit extraction profiles. Completed caches are reused;
logs and retry directories stay under the profile's per-mod `scene-assets`
folder. Automatic preparation is delivered for Windows x64. Advanced source
users can run `tools/prepare_assets.py` with matching local build dependencies;
this is not evidence of a validated Linux game runtime. Installation and
fallback details are in [QUICKSTART.md](QUICKSTART.md).

The optional Garage/Original ship requires a separately validated provider and
resources. Retail-disc preparation deliberately excludes live Original/cockpit
captures. Selecting a custom flight presentation never grants its base ship or
installs a native landed actor.

## Verification and rollback

Host suites cover public-prefix guards, optional capability fallbacks, ship
registry copying/bounds/hooks, real Session control paths, renderer submissions
through a recording facade, and cache/process orchestration. These checks are
separate from executing the extractor on an owned ISO, in-game PAL/NTSC travel,
GPU output, native save behavior, physical audio and frame pacing.

[The 22 November receipt](validation/official-sdk-2026-11-22.json) records the
older 0.8.4 artifacts, public-prefix builds and bounded Windows PAL gameplay
scenarios. Its bundled 187-file local pack and performance observations are
historical evidence for those artifacts, not contents or guarantees of the
code-only 0.9.0 preview. [VALIDATION.md](VALIDATION.md) also contains earlier
build-specific results. Do not combine them into a claim that every campaign,
region, graphics backend or mod combination has been tested.

The private transport's CPU suites can be built separately against the patched
client sources:

```powershell
cmake -S tools/client-bridge-tests -B build/scene-tests -DOPENRAC_CLIENT_SOURCE="<OpenRAC-checkout>"
cmake --build build/scene-tests --config Release
ctest --test-dir build/scene-tests -C Release --output-on-failure
```

For rollback, close the game and restore the matching previous client,
mod package and profile configuration together. Source reversal is separate:

```powershell
python tools/official-client/prepare_client.py "<OpenRAC-checkout>" --revert
```

Reversal refuses conflicting local changes. It does not remove game data,
saves, settings or resource caches. The release includes the bridge source
patch; upstream transport availability must be established separately.
