# Pinned local client

`space-scene.patch` carries the private scene/audio transport onto the exact
upstream commit in `source.json`. The public `openrac_api` header and its table
remain unchanged. Two native R&C1 hook bindings are registered through the
existing binding catalogue and generated wrappers.

Use a separate source checkout for the client build. This is a build input,
not a fork of Space Voyages gameplay. All mod changes remain on `main`.
The script refuses a different upstream revision and does not switch branches,
reset files, fetch, stage, commit or publish anything.

```powershell
python prepare_client.py <OpenRAC-checkout> --check
python prepare_client.py <OpenRAC-checkout> --apply
```

Build `openrac-rac1-pal` using that checkout's normal Windows/Clang instructions
in `port/README.md` and `port/CMakePresets.json`. The decompilation sources
and the player's disc assets are still required. Build the mod against that
checkout's `sdk/cmake`. The delivered local validation uses Windows x64 PAL;
generated regional hook rows alone do not establish NTSC/PAL-v1/Japanese proof.

The patch retains the existing 60 Hz temporary-scene clock, native sound device
and master volume groups. Rendering is synchronous on the game thread, declared
with `vulkan_queue` in the mod manifest. The four temporary-scene draw entry
points use explicit upstream graph passes for their bound resources; ordinary
game draws retain the upstream validation rules.

For rollback, first close that client and restore the matching prior executable,
mod DLL and manifest together. Source rollback is independently available:

```powershell
python prepare_client.py <OpenRAC-checkout> --revert
```

Reversal stops if local changes prevent a clean patch reversal. It does not
remove saves, assets, settings or any build directory. Do not apply the former
private-SDK DLL to this public-SDK client or the converse.

This material prepares local integration. It is not an upstream PR and does
not contain game assets, disc images or generated retail level data.
