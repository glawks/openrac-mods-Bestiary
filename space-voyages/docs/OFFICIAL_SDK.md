# Official SDK: stock-client build

Space Voyages **0.9.0-preview.2** targets the official OpenRAC public mod
interface **1.42**, Windows x64 and **PAL Europe v2.00** (`SCES_509.16`).
It is a normal mod using the stock client's public presentation APIs and named
ship hooks. No private scene/audio transport, source patch or replacement
OpenRAC executable is required for this build.

The stock backend is distinct from historical bridge builds. Their native
receipts and API 1.20 minimum do not certify the 1.42 backend. The old 0.8.0
release remains unchanged. Current release readiness is recorded in
[VALIDATION.md](VALIDATION.md), scoped to exact artifacts and scenarios.

## Runtime integration

The two travel hooks are `rac1.ship.travel_to` and
`rac1.ship.init_transition`. They retain the original departure and landing
sequences and the selected canonical carrier. The autosave hook
`rac1.save.request_autosave` keeps canonical ship preference in the normal
per-save mod-data lifecycle. Mandatory story travel remains native.

Space presentation uses official camera, visibility, prop and overlay APIs.
The mod prepares plugin-local GLB models and WAV effects from a verified local
canonical cache. The engine owns rendering and sound playback. Original Gemlik
music uses the native PAL streaming path; sound effects use public sound
handles. Game Music/Effects settings and OpenRAC master volume remain applicable.
No external audio device or separate scene renderer is installed.

The DLL checks capabilities and required bindings. Building against SDK 1.42
does not substitute for checking the running client's public interface and the
PAL game revision. NTSC-U has a canonical extraction profile, but this preview
advertises only PAL native gameplay.

## Public services and persistence

[SDK42.md](SDK42.md) describes the size/minor/function-pointer guards and
service lifetime. SDK 1.42 publishes `space-voyages/travel` and
`space-voyages/ships`; consumers discover them after mods finish loading.
Separate exported queries remain available. The [travel API v1](API.md) is
unchanged; the [ship-provider API](SHIP_PROVIDERS.md) is a separate table.

Canonical preference remains a versioned 12-byte payload in the normal `.moddata`
sidecar. It records canonical identity and observed ownership, not a space
position or pointers. Unknown/malformed future data is left unwritten.
New story acquisitions restore the physically boarded ship as the default;
an optional garage provider owns its own selection. Authored ship visuals do
not grant a canonical base or install a custom landed actor.

## Build the mod

Use the official SDK CMake package identified by [sdk.lock](../sdk.lock).
From the `space-voyages` directory with an x64 Visual Studio C++ toolchain:

```powershell
cmake -S . -B build/space-voyages -A x64 -DOpenRACMod_DIR="<OpenRAC>/sdk/cmake" -DSPACE_VOYAGES_STOCK_CLIENT=ON
cmake --build build/space-voyages --config Release
ctest --test-dir build/space-voyages -C Release --output-on-failure
```

SDK 1.42 selects the stock backend by default; the explicit option makes the
intended build clear. CMake generates an API 1.42 manifest with the named ship
hooks. The output is `build/space-voyages/package/space_voyages`.
A mod-only build does not create the bundled extractor.

## Build the complete Windows package

In a separate Python 3.12 build environment, install the pinned build-only
dependencies and freeze the extractor:

```powershell
python -m pip install -r tools/requirements-assets-build.txt
python tools/freeze_assets.py --out build/extractor --work build/extractor-work
python tools/package_release.py --build-package build/space-voyages/package/space_voyages --helper-dir build/extractor --out dist/space-voyages
```

The output directory must be new. It receives the installable Windows ZIP,
corresponding source ZIP, release audit and SHA-256 checksums. The frozen helper
includes its code, required runtimes, offline audio helper and license notices;
packaging reads no game installation. Players need no Python or separate editor.

Only code, authored resources, runtime dependencies and notices belong in the
public package. Exclude client executables, disc images, extracted models,
textures/audio, caches, cards and RAM captures. The explicit packager audits
its allowlist and matching source. [ASSET_PREPARATION.md](ASSET_PREPARATION.md)
documents the local-only output and cache verification.

## First launch

The public `game_data_dir` service locates the player's installed game data.
Leave `assets_directory` empty for automatic setup. The helper first creates
`<mod-data>/scene-assets/native-assets-v1-pal`, then the stock API representation
at `<plugin>/assets/native-sdk42-v1-pal`. These separate caches are required
because public file-loading APIs resolve resources within the installed plugin.
The source ISO remains unchanged; both output locations must be writable.

Completed verified caches are reused. Failed or damaged output is not
silently accepted: preparation uses a fresh sibling retry folder. Logs are
`<mod-data>/scene-assets/prepare-pal.log` and `prepare-native.log`.
See the [IT/EN quick start](QUICKSTART.md) for installation and recovery.
The optional Original/Garage hull still requires separately validated provider
resources; disc preparation does not create a live cockpit capture.

## Verification and rollback

Host suites exercise capability guards, services, travel state/control paths,
prop/overlay submissions, native-audio calls, provider bounds and asset/cache
orchestration. They do not prove actual GPU output, audible playback, campaign
travel, saves or frame pacing. Those require native checks against the exact
packaged DLL and official client. Release publication stays gated on that proof.

Historical [22 November evidence](validation/official-sdk-2026-11-22.json)
concerns the older bridge-based 0.8.4 artifacts, including its private local
resource bundle. It is not a stock-client receipt or content of this package.
Do not combine older results into a complete-campaign or cross-region claim.

For rollback, close the game and disable/remove this mod through the launcher,
or restore the previous matching mod and configuration. The official client
requires no patch reversal. Keep any older bridge build with its own matching
profile and instructions; do not mix the DLLs or API assumptions.
