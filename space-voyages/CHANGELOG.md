# Changelog

## 0.9.0-preview.1 — 2026-12-03

### Added

- A bundled Windows asset preparer reads the player's own PAL v2.00 or NTSC-U
  disc data. It creates a private, atomic cache with all 18 destinations, three
  canonical ships, flight effects, asteroids, weapons and Gemlik audio.
- Complete cache checksum and format validation before reuse, with a fresh
  sibling cache after corruption. Original game data is opened read-only.
- A versioned C API for additional flight presentations, localized names,
  eligibility callbacks and exhaust hardpoints. A small authored C99 ship
  provider demonstrates the public interface without game resources.
- An English/Italian installation guide and independently buildable SDK tests.

### Changed

- Build against public SDK 1.42, using its service registry, game language and
  installed-data lookup when the runtime exposes them. Earlier compatible
  bridge clients retain size-checked fallbacks and the travel API v1.
- Use the production PAL native boarding confirmation, ship selection,
  remembered canonical preference, Select map/route, asteroid hit feedback and
  inherited game audio settings from the previously private 0.8.4 baseline.
- Keep scene/audio transport outside the public SDK table, in a versioned
  private bridge. The pinned source patch and reversible preparation tool are
  supplied; no modified game program is distributed.

### Scope

- Native gameplay in this preview is PAL. NTSC-U extraction and bindings have
  host coverage; the shipped manifest does not advertise NTSC gameplay.
- The Original/Garage ship needs its optional, separately validated provider
  resources. The automatic canonical pack does not invent a substitute model.
- SDK 1.42 alone cannot host this scene. A matching private bridge client is
  still required. Planetary flight and resident-station experiments are absent.
- The old 0.8.0 release and its historical source/validation remain available
  at the `space-voyages-v0.8.0` tag.
