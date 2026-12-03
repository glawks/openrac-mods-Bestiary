# Local game asset preparation

**0.9.0-preview.3 · official SDK 1.42 stock client · Windows x64 / PAL v2.00**

The public Space Voyages package contains **zero Ratchet & Clank assets**.
It ships executable/source tools and their licenses. Models, textures, fonts,
effects, and PCM audio are derived on the player's computer from their own disc.
The preparer never downloads resources, launches the game, opens an audio
device, changes the source ISO/exports, or requires a private RAM capture.

## Two local caches

Leave `assets_directory` empty for normal first-run preparation. The complete
Windows package contains the helper; players need no Python or separate editor.
The official SDK backend prepares two distinct outputs:

| Cache | Automatic location | Purpose |
| --- | --- | --- |
| Canonical resources | `<mod-data>/scene-assets/native-assets-v1-pal` | Verified scene data read by the mod and the converter |
| Stock SDK resources | `<plugin>/assets/native-sdk42-v1-pal` | Plugin-relative GLB models, images and WAV effects for official APIs |

`<mod-data>` is the host-provided per-mod data directory; `<plugin>` is the
installed Space Voyages folder. Both must be writable. Damaged output is not
reused: a fresh sibling may receive a `-retry-N` suffix. The logs are
`<mod-data>/scene-assets/prepare-pal.log` and `prepare-native.log`.
The public prop/sound file APIs require resources under the plugin folder,
so copying only a canonical cache into mod data is insufficient.

Both caches contain player-derived game resources. **Keep them out of source
control, public packages and uploads.** The helper reads source data without
changing it, publishes new outputs atomically, and verifies completed caches
before reuse. No private bridge or patched client is required.

## Manual canonical preparation

The Windows mod can invoke the bundled helper on first load. Manual use is:

```powershell
.\tools\windows-x86_64\space-voyages-assets.exe `
  --data "C:\Games\OpenRAC\active\rac1\data" `
  --region pal `
  --out "$env:LOCALAPPDATA\openrac\space-voyages\native-assets-v1-pal"
```

`--data` accepts an ISO directly or the installed game/data directory that
contains it. It recognises OpenRAC's `iso_data/rac1/disc.iso` layout and searches
only inside the supplied directory, to a bounded depth. The ISO must remain
available; an extracted boot executable without its disc image is insufficient.
Supported discs are PAL Europe v2.00 (`SCES_509.16`) and NTSC-U v1.00
(`SCUS_971.99`). The executable's known size and SHA-1 identify the region;
file names alone are never trusted. Other PAL revisions/Japanese discs are
rejected rather than using the wrong source offsets.

`--out` must be a **new** directory. A previous complete cache is checked with:

```powershell
.\tools\windows-x86_64\space-voyages-assets.exe --verify "C:\path\to\native-assets-v1-pal" --region pal
```

Verification is portable: it needs no source ISO, old temporary build directory,
external editor, Python installation or audio helper. It checks the complete
SHA-256 inventory, geometry/index/texture dimensions, finite unit normals,
JSON/TSV agreement, catalog completeness, and all 13 PCM role dimensions.
It detects missing, added or changed cache files.

## Stock SDK conversion and verification

For a manual setup, run the bundled helper from the installed plugin folder
after canonical preparation. Choose a **new** output inside that plugin:

```powershell
.\tools\windows-x86_64\space-voyages-assets.exe --native-from "C:\path\to\native-assets-v1-pal" --region pal --out ".\assets\native-sdk42-v1-pal"
.\tools\windows-x86_64\space-voyages-assets.exe --verify-native ".\assets\native-sdk42-v1-pal"
```

`--native-from` accepts a complete, verified canonical cache. It converts the
models into stock prop GLB groups, preserves authored/native color data, and
writes 16-bit WAV effects with exact intro/loop slices. The native PAL music
stream uses the original disc sector metadata; the runtime opens no external
audio device. Existing output is refused, and the canonical source is checked
unchanged before publication.

The output contains `native-assets.tsv`, `native-assets.json`,
`native-inventory.sha256` and `native-ready.txt`. The marker is
`SVSDK42ASSET1\npal\n`; the inventory and manifest describe the files and
verified source. `--verify-native` checks the completed representation without
requiring the original temporary directory. Runtime checks the regional marker
and inventory before reuse. These are local files, never package contents.

The source invocation is `python tools/prepare_assets.py --native-from ...`
with the same options and build dependencies. NTSC-U canonical extraction
does not enable the PAL-only stock gameplay manifest or certify NTSC audio.

## First preparation

Allow several minutes and roughly 2 GiB of temporary free disk space. The helper
prints progress to stdout; the mod's bootstrap captures it in its preparation
log. The first complete PAL preparation measured 373.453 seconds on the author's
computer for the canonical pipeline; it is not a timing guarantee for the
two-stage stock setup. Subsequent loads use the complete caches. Temporary files are created
beside the requested output and cleaned up after success or a reported failure.

The pipeline uses the established OpenRAC editor's readers and native audio
code. Its versioned source subset is in `tools/vendor/openrac`; `UPSTREAM.json`
records every file's size and SHA-256. It is pinned to the format-4 editor and
matching SoundPlayer/SPU API used by this asset pipeline, independently of the
runtime SDK. The newest OpenRAC extractor has evolved its export and audio APIs;
an unrelated installed editor is not imported implicitly.

Only required levels are exported: Blarg 6, Gemlik 13, Drek's fleet 17, and the
native flight scene 98. All station terrain and placed TIE LOD0 geometry is
retained, with original lighting, texture wrapping, and lossless padded atlases.
Only required Moby classes are exported: cinematic ships 531/532/533, native
asteroids 212/1412, and the Gemlik laser 1009. Native globe previews, font metrics,
radar, flames, health, reticle, and Gemlik audio are read directly from the disc.

The resulting canonical pack has:

- 15 planetary globes and three distinct station/fleet assemblies: 18 destinations.
- Three canonical ships, two native asteroid variants, native weapon/effect data.
- 13 semantic audio roles rendered locally by the matching OpenRAC SPU/ADSR code,
  original Gemlik requested music tracks 2/3, neutral gain/pitch, native loop points,
  and the reviewed destruction-distance profile.
- No dependency on the optional Original/Garage hull, cockpit, Ratchet/Clank crew,
  or any private RAM/pose capture.

Optional `--levels "C:\path\to\port\pal"` reuses existing **unmodified format-4**
OpenRAC exports. Levels 6, 13, 17 and 98 must match the verified region. If an
installed export uses another format, omit this option: the bundled reader
creates its own temporary exports. Model/texture/topology consistency is checked
by each builder before it extends the pack. No graphics-pack override is used.

## Cache contract

Pipeline version 1 publishes into a cache such as `native-assets-v1-pal`.
All stages operate in a fresh sibling directory. After every stage's source and
output checks and a final self-contained verification, the helper writes:

- `asset-manifest.json`: schema 1, pipeline_version 1, status `complete`, verified
  region and boot identity, canonical catalog, source-code/helper hashes, stage
  results, source-unchanged result, elapsed time, and full relative-file SHA-256
  inventory. No path outside the cache is required by the cache verifier.
- `cache-ready.txt`: exact bytes `SVASSET1\npal\n` or `SVASSET1\nntsc\n`.
- `cache-inventory.sha256`: deterministic sorted standard `sha256sum` records,
  `<64 lowercase hexadecimal characters>  <relative path>\n`, covering all
  runtime files and provenance metadata. Only these three top-level control
  files are excluded to avoid self-reference. The DLL verifies every listed
  file before reusing a cache.

The complete staging directory is then renamed to the new output on the same
volume. Existing outputs are refused; incomplete directories are never reused.
The historical provenance JSON files retain their original source/stage paths as
audit information. Use `--verify` above to check a published cache; the older
individual builder verifiers additionally compare their temporary parents while
the pipeline is running.

Do not upload the generated cache, level exports, source audio staging files,
or any private assets with a public release. The mod publisher should package
only authored mod source/binaries, the frozen preparer, and license notices.

## Build the self-contained Windows helper

Python 3.12, an x64 Visual Studio C++ toolchain/CMake, and the pinned build
requirements are needed by maintainers. Players need none of them.

```powershell
python -m pip install -r tools/requirements-assets-build.txt
python tools/freeze_assets.py --out build/asset-tools/windows-x86_64 --work build/asset-tools/work
```

`--cmake` may name CMake's full executable path. The build first compiles the
native offline audio helper using only the vendored OpenRAC C++ sources, with a
static MSVC runtime. The launcher `space-voyages-assets.exe` and its `_internal/`
folder are installed together. Python, Pillow and the audio baker ship as
separately inspectable native files. Keep `LICENSES/` and `build-info.json` beside
the executable. For a prebuilt matching
audio helper use `--audio-baker path/to/space_native_audio_bake.exe`.

A source-only invocation is also supported after building `tools/audio_bake`:

```powershell
python tools/prepare_assets.py --data "C:\Discs\owned.iso" --region pal --out local-assets/new-cache `
  --audio-baker build/audio/Release/space_native_audio_bake.exe
python -m unittest discover -s tools -p test_prepare_assets.py -v
```

The mod source and vendored readers are the corresponding source for the frozen
helper. `tools/vendor_openrac.py` can reproduce its source subset from the
documented compatible OpenRAC snapshot into a new directory. Refreshing to a new
reader/audio API requires fresh full-disc validation for each supported region.
The vendor preserves the MIT editor license, GPL-3.0-or-later notices for shared
tools/audio code, and upstream third-party notices. These licenses cover the
tools and never grant redistribution rights to the game resources.
