# Changelog

## [0.2.1] - 2026-12-04

### Added

- Start a French, German, or Spanish translation from a blank JSON template. The preview selects the template automatically with the game language. Unfilled fields use English. A Japanese template is included for future NTSC-J support.

### Changed

- Use English throughout the release notes, README, catalog references, and bundled installation guides.
- Render French ligatures as letter pairs when the native font lacks a matching glyph.

### Fixed

- Fit long translated Bestiary titles on a single line in the native title box.

## [0.2.0] - 2026-12-04

### Added

- Edit enemy names, descriptions and menu labels in JSON. Reopen Bestiary to load changes or select another language in the mod settings.

### Changed

- Browse all 63 entries using the native Help → Moves list, with the selected portrait and a single description alongside it.
- Read 59 Italian descriptions reproduced verbatim from the research report, with English translations. Four description panels are blank because the report provides no UI text for them.

### Fixed

- Returning from an enemy restores the original pause menu layout and keeps Bestiary selected.

## [0.1.0] - 2026-12-04

### Added

- Browse 63 illustrated enemy and boss entries in one continuous list from the pause menu.
- Read enemy behavior, locations and tips in English or Italian. The list remembers the last entry opened.
- Run the experimental preview on Windows x64 with an owned PAL v2.00 or NTSC-U disc and the matching OpenRAC test build.

[0.2.1]: https://github.com/noire342/openrac-mods/compare/bestiary-v0.2.0...bestiary-v0.2.1
[0.2.0]: https://github.com/noire342/openrac-mods/compare/bestiary-v0.1.0...bestiary-v0.2.0
[0.1.0]: https://github.com/noire342/openrac-mods/releases/tag/bestiary-v0.1.0
