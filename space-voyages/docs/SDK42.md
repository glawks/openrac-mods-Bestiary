# Optional public SDK services

Space Voyages keeps the public API 1.20 baseline. Building with SDK 1.42
enables these optional calls only when the running host reports major 1,
the required minor and a long enough table, and the function pointers exist.
The former private SDK 1.17 is a separate build: its tail is never inspected
as a public capability. Existing labels, hook chaining and save data retain
their earlier fallback behavior.

| Interface | Requirement | Fallback |
| --- | --- | --- |
| `language(native_fallback)` | 1.35 `game_language` | The caller's existing disc-language result |
| `game_data_dir(game, out, capacity)` | 1.33 `game_data_dir` | Empty output and the SDK error code |
| `mod_services_supported()` | 1.42 service callbacks and lookup | `false` |
| `on_mods_loaded(fn, user)` | 1.42, during mod load | SDK error code |
| `provide_service(name, version, static_table, table_size)` | 1.42, during mod load | SDK error code |
| `find_service(name, min_version, min_table_size)` | 1.42 | Empty `ModService` |

The language adapter maps official `it` to Italian. Other supported official
codes (`en`, `fr`, `de`, `es`, `ja`) use the existing English mod text. A
missing call or malformed response uses the supplied fallback. No additional
translation or native game-language override is introduced.

Game paths are UTF-8 and read-only. The manifest declares `reads_games` for
the games the mod reads; the running game is always allowed by the host.
The caller supplies the path buffer. Positive results are accepted only when
the full reported path fits and the first zero terminator is at that length.
Failures clear the first output byte, so a partial path cannot be reused.
The host distinguishes missing game data (`0`), unavailable/short buffers
(`OPENRAC_HOOK_UNKNOWN`) and undeclared cross-game reads
(`OPENRAC_HOOK_REFUSED`). Asset preparation owns any older-client fallback.

## Service lifetime and load ordering

Register provider tables and the `on_mods_loaded` callback inside
`openrac_mod_load`. Table names start with the mod id and a slash, such as
`space-voyages/travel`. Tables are plain C structs with `uint32_t size` first.
Use immutable static table storage: OpenRAC borrows its pointer and does not
copy it. Callback functions and their `user` context must also remain valid
until unload. `SdkServices` itself owns none of this storage; destroying a
temporary facade cannot invalidate a registered table or callback.

Perform discovery in the `on_mods_loaded` callback or later. This includes
providers loaded after the consumer. That callback runs once before the
first game tick; registration from it is already too late. Registration
methods preserve the host's duplicate-name and too-late error codes.

`find_service` returns borrowed `table`, `provider`, `version` and `table_size`
metadata. It rejects a failed lookup, an older version, absent provider id,
short descriptor, null table, short registered table and inconsistent size
prefix. `table_size` is the provider's validated size prefix, bounded by the
registered allocation. Pass the complete required prefix size before casting
or reading provider-specific members. The provider documents callback thread,
ownership and behavioral semantics; service lookup grants no extra authority.

## Remaining engine requirement

Official SDK 1.42 still has no equivalent of the temporary exclusive scene
and scene-audio transport used by Space Voyages. The separately versioned
private scene bridge remains mandatory. Using these official services does
not make the mod work with an unmodified official client. SDK unit tests
verify host capability behavior; they do not prove gameplay or rendering.

## Adapter verification

On 3 December 2026, `space_sdk_services` built and passed in separate Windows
x64 Release configurations using the private 1.17, public 1.20, public 1.31
and public 1.42 SDK headers. The 1.42 run additionally exercises older 1.20
and 1.31 runtime minors despite populated newer function pointers, and real
guard pages immediately after each available optional API prefix. Tests cover
language fallback, UTF-8 paths, malformed/partial output, static table and
callback lifetime, discovery after load, duplicate/late registration, malformed
service metadata, existing button labels, saves and hook-chain behavior.
