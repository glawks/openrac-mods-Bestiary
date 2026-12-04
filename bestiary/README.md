# Bestiary

> [!WARNING]
> **EXPERIMENTAL PREVIEW. FULL CAMPAIGN UNTESTED.**
>
> Focused menu tests covered Windows x64, PAL v2.00, and NTSC-U. Bug and unusual
> crash reports are welcome. Include the mod and OpenRAC versions, disc edition,
> planet, steps to reproduce, and the log or crash report if available.
> [Report an issue](https://github.com/noire342/openrac-mods/issues/new).

Open **Pause → Bestiary** in Ratchet & Clank to browse an illustrated list of 63
enemies and bosses. The portrait and description update alongside the native
**Help → Moves** list. Every entry is available from the first pause.

The 59 Italian descriptions reproduce the UI text of `deep-research-report.md`.
The English descriptions translate those same lines. Four entries have blank
description panels because the report provides no UI text for them. The catalog
includes a reference for each entry. [Catalog and sources](https://github.com/noire342/openrac-mods/blob/main/bestiary/CATALOG.md).

Bestiary renders portraits from levels that OpenRAC extracted from your disc and
caches them locally. Some creatures use editorial Italian names where the game
doesn't establish one.

## Install on Windows

Download and extract the full Windows x64 preview. Run `Start-PAL.cmd` for PAL
v2.00 (`SCES_509.16`) or `Start-NTSC.cmd` for NTSC-U (`SCUS_971.99`). The disc
and level data must already be prepared by the OpenRAC launcher. The preview
opens on Kerwan and keeps test saves in the extracted folder. The standalone
mod ZIP requires the experimental OpenRAC build with the pause menu API 1.43
included in the full preview. [Download the preview](https://github.com/noire342/openrac-mods/releases/tag/bestiary-v0.2.1).

## Edit translations

The preview includes these UTF-8 files in `plugins/bestiary/locales/`.

| Game language | File | Contents |
|---|---|---|
| English | `en.json` | English text |
| Italian | `it.json` | Italian text |
| French | `fr.json` | Blank template |
| German | `de.json` | Blank template |
| Spanish | `es.json` | Blank template |
| Japanese | `ja.json` | Blank template for future NTSC-J support |

The `auto` setting follows the game language on PAL v2.00 and NTSC-U, the two
editions supported by this preview. The Japanese edition requires separate
runtime support. To keep edits across updates, copy the locale file to
`mod-data/bestiary/locales` in the game's data folder and edit that copy. You can
also enter a locale code like `fr` in the mod's **Language** setting. Close and
reopen Bestiary to load your edits.

```json
{
  "ui": { "title": "Bestiaire" },
  "entries": {
    "horned-toad": {
      "name": "Crapaud cornu",
      "description": "Un petit crapaud de Veldin."
    }
  }
}
```

Keep IDs such as `horned-toad` as written. Replace each `null` with a translated
string when it's ready. Missing, invalid, or `null` values use the packaged
locale and then English. An empty `description` (`""`) leaves the panel blank.
Use short names and descriptions that fit in the native panel.

## Build from source

Use the SDK from the matching OpenRAC source checkout. The release includes the
port and mod patches with their base revisions and build instructions.

```powershell
cmake -S bestiary -B build-bestiary -DOpenRACMod_DIR=<OpenRAC>/sdk/cmake
cmake --build build-bestiary --config Release
ctest --test-dir build-bestiary -C Release --output-on-failure
```

In the full mods tree, enable the same target with `BUILD_BESTIARY=ON`.
The 1.43 SDK package tools can turn `build-bestiary/package/bestiary` into a
launcher ZIP. To audit every portrait against a local extract, run
`bestiary_test.exe` with the levels directory and a scratch cache directory.
