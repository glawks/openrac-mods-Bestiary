# Ship providers

`include/space_voyages_ships.h` is a separate, MIT-licensed C ABI for adding
**spaceflight presentations**. It supplements `space_voyages_api.h` without
changing the existing v1 travel state/listener table or `ShipIdentity`.
The implementation uploads the authored mesh and its hardpoints, lists its
localized name in both ship menus, and selects it for the current voyage.
No raw game assets belong in a provider or the source release.

## Build and use the working example

The C99 example in `examples/ship-provider` adds an independently authored,
blue geometric scout with two engine mounts. Its `Show scout` setting is a
live availability gate. From this directory:

```powershell
cmake -S examples/ship-provider -B build/scout `
  -DOpenRACMod_DIR=C:/path/to/OpenRAC/sdk/cmake
cmake --build build/scout --config Release
```

Install the SDK-generated `build/scout/package/space_voyages_scout` folder
alongside Space Voyages in the normal mod location. Build with SDK1.42; the
example targets public SDK1.20 and uses the SDK1.42 service registry when
available, with an existing-library export fallback on older hosts. It also
needs Space Voyages and its locally prepared resources. The stock preview uses
official public SDK 1.42 on PAL Europe v2.00, without a private bridge or patched
client; the consumer's older-host fallback does not lower that requirement.
Board an owned Green ship,
enter freeflight, open the normal ship menu, and choose **Authored Scout** /
**Esploratore**. It is an additive menu option; the canonical entries remain.
This example has a separate strict C99 build check. Its gameplay appearance
still needs testing in the actual game; host tests exercise submitted draws.

## Discovery and versioning

During `openrac_mod_load`, register an `on_mods_loaded` callback on SDK1.42.
On older hosts reserve an `on_frame` callback and register only on a later
frame after load succeeds. Never register provider pointers before a load can
still fail: the loader does not invoke unload for a failed load. In the later
callback call `service_find` for `SPACE_VOYAGES_SHIPS_SERVICE_NAME`
(`space-voyages/ships`) and minimum version1. Check both the returned
`table_size` and the table's `size` before accessing it. The standalone example
shows the complete process and handles an absent service without crashing.
SDK1.42 keeps discovered service tables valid until program shutdown.

Hosts with the older Space Voyages transport can use the fallback export
`openrac_space_voyages_ships_query(1)` from the already loaded Space Voyages
library. Do not load a second library instance, assume a filesystem path,
or cast the older `openrac_space_voyages_query` return value to the new table.
The older export still returns exactly its original travel table. Declare
`"load": {"after": ["space-voyages"]}` for the fallback. The example uses
`GetModuleHandle` on the SDK-packaged library basename on Windows (never
`LoadLibrary`); on older POSIX hosts the fallback requires global mod exports.
If the symbol is unavailable the example logs and stays inactive. SDK1.42
service discovery avoids platform-specific export visibility.
Future compatible additions grow the table's tail/version; incompatible
contracts require a new service name. Callers supply the descriptor, mesh and
selection struct `size`; vertex and mount layouts are fixed by their v1 types.

## Identity, ownership and native landing

A provider chooses one validated canonical `base_identity`: Original(0),
Green(1), Red(2), or Purple(3). This determines ownership, native landing
carrier, existing flight behavior, weapons, audio profile and save preference.
The provider's callback can further restrict availability. It cannot grant an
unacquired ship, bypass the Original asset/cockpit validation, override a
loaded garage provider's ownership, or create a new canonical ship identity.
All canonical models, names and unlock conditions stay intact.

The custom model is used in the Space Voyages scene, including its local
approach. **Native boarding, arrival cinematics and landed actors keep the
canonical model/carrier.** A separate world/garage mod must implement and
validate any custom landed appearance. This interface does not support
arbitrary native skeletons, boarding animation banks or cutscene rigs. Do not
advertise a flight visual as a new native campaign ship.

Selection lasts for the current voyage. Only the canonical base is stored in
Space Voyages' existing save preference. Runtime registration tokens are not
persistent IDs. Providers wanting persistence must store their namespaced
ship ID in their own save data, register again at startup, and restore the new
token when freeflight and ownership allow it. There is no auto-equip while
boarding and no automatic save-format upgrade.

## Definition and asset contract

`register_ship` accepts one definition and returns an opaque ownership token.
IDs are unique lowercase ASCII namespaced strings, 1..63 bytes, containing a
dot, with only `a-z`, `0-9`, `.`, `_` and `-`. The first accepted ID wins;
a duplicate is rejected without replacing its mesh or callbacks. Names in
both English and Italian are required and contain 1..40 printable ASCII
bytes, matching the current bitmap HUD's glyph set.

Provide 1..8 mesh parts with local positions, normals, UVs, triangle-list
32-bit indices and tightly packed RGBA8 textures. Geometry uses the same
spaceflight coordinate system as the canonical bake: **+X forward, +Z up**,
with the model pivot at the ship center, in game world units. Positions and
mounts must stay within +/-100 units. Normals and exhaust directions must be
finite, nonzero and have components within +/-1.01. UVs must be finite and
within +/-16. Textures use clamp-to-edge sampling. Alpha mode is 0 opaque,
1 mask or 2 straight-alpha blend; mask cutoff is in [0,1]. Mesh parts share
one ship transform; no animation, custom shader or native material rig is
implied by this v1 contract.

Bounds per ship: 32,768 vertices total, 98,304 indices total, each texture
at most 1024x1024, at most 8 MiB copied geometry/index/texture data, and up to
16 engine mounts. The registry admits at most 8 ships and 32 MiB copied mesh
data in total. Indices must reference existing vertices and the index count
must be divisible by 3. Exhaust radius/length must be finite and in (0,100];
color channels are in [0,2]. Exhaust uses the base scene's available flame
sprite, with the provider's own mounts; absent flame artwork or disabled
engine flames leaves exhaust off.

Every string, mesh buffer, texture and engine mount is **deep copied before
registration returns**. Stack-local definitions are valid. Invalid definitions
and capacity failures leave the registry and output token unchanged. No
asset filenames or paths are accepted; a provider can independently load its
own lightweight descriptor into these arrays, register it, then free those
CPU buffers. This avoids shared asset-pack layout assumptions. Allocation
failure returns `CAPACITY`; the API does not sandbox invalid pointers from a
native DLL sharing the process.

## Lifecycle and callbacks

Call the API only on the game's thread. Registration/removal is allowed only
while grounded, outside boarding/transition/native menus/transient scenes,
and after all scene GPU resources have closed. Otherwise it returns `BUSY`;
retry after returning to the native world. Resources and callback pointers
remain owned/live until successful removal. Treat the token as an ownership
capability: remove only a token returned to your provider. Tokens are not
reused during the session; an exhausted token space rejects registration.

`select_ship(token)` succeeds only in living freeflight and when both the
canonical base and provider gate allow it. Token0 restores the current base's
canonical visual. `get_selection` returns the current base plus token. The
normal menus use the same validation, so an API request cannot bypass them.

Optional hooks receive an immutable context snapshot:

- `available`: return nonzero to allow the owned base. Keep it cheap; it can
  run for menu refreshes, selection and simulation ticks. Avoid I/O or native
  world mutation. Revoking the selected visual falls back to its canonical
  model on the next scene tick and emits `GATE_CLOSED`.
- `before_select`: return nonzero to accept a requested custom selection.
  A veto leaves the prior selection intact.
- `event`: receives `SELECTED`, `DESELECTED` or `GATE_CLOSED` after state
  changes. The context names the resulting current selection. Ending a
  voyage emits `DESELECTED` when native frame processing resumes.

Callback functions and `user` are borrowed and must stay valid until successful
unregistration (or process shutdown after gameplay has stopped). They must not
throw or recursively mutate the service. Reentrant register, unregister and
selection attempts return `BUSY`. Read-only selection queries are permitted.
Callback exceptions are contained defensively: a failing gate/veto rejects,
and a failing event is ignored. Hooks are never invoked from GPU draw code.
SDK1.42 unloads DLLs at program exit; a future hot-unload host must defer
unloading provider code when unregister returns `BUSY`.

## Validation

`space_ship_registry` covers deep-copy ownership, duplicates, limits, validation,
stale tokens and callback reentry. `space_session` exercises real menu roster,
provider selection/veto/gating, original ownership, canonical carrier and native
RAM preservation. `space_renderer` records actual GL submissions to verify
custom hull selection and provider hardpoints, canonical simulation identity,
and resource release. These are host tests, not physical gameplay proof.
