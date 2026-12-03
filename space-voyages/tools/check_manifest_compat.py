#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Validate the manifest with the official SDK schema and two pinned private hooks.

This does not certify stock-client compatibility. The unmodified SDK's hook
table is copied into a temporary directory, extended only with the two exact
rows from the hash-verified client patch, and passed to the SDK's own checker.
The SDK checkout and the patch are never modified.
"""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SDK_COMMIT = '77eb8339821ed5ad9ee2fabf0d81b83b970126b4'
CLIENT_COMMIT = 'b74a17989d3b8fe79474c23aee4f9d896fa35f6e'
PATCH_SHA256 = '81ea50f45bed07c3a5326b6ce826249b0e4b46cc40a94d96331ad0107dc7a691'
PRIVATE_ROWS = {
    'rac1.level.initialize_runtime': 'rac1.level.initialize_runtime\tpal:00232278\tFUN_00230f60,Level_InitializeRuntime,func_00232278',
    'rac1.space.transition': 'rac1.space.transition\tpal:00233308\tFUN_00231ff0,Space_Transition,func_00233308',
}


def private_rows(mod_root=ROOT):
    folder = mod_root / 'tools/official-client'
    pin = json.loads((folder / 'source.json').read_text(encoding='utf-8'))
    if (pin.get('upstream_commit'), pin.get('patch'), pin.get('patch_sha256'), pin.get('private_bridge_abi')) != (
            CLIENT_COMMIT, 'space-scene.patch', PATCH_SHA256, 1):
        raise ValueError('Client source pin differs from the reviewed private transport')
    patch = (folder / 'space-scene.patch').read_bytes()
    if hashlib.sha256(patch).hexdigest() != PATCH_SHA256:
        raise ValueError('Private client patch SHA-256 differs from its reviewed pin')
    rows = {}
    for raw in patch.splitlines():
        if raw.startswith(b'+rac1.') and b'\t' in raw:
            line = raw[1:].decode('utf-8')
            name = line.split('\t', 1)[0]
            if name in PRIVATE_ROWS:
                if name in rows:
                    raise ValueError('Duplicate private ids.lock row in client patch')
                rows[name] = line
    if rows != PRIVATE_ROWS:
        raise ValueError('The exact two private hook rows are absent from the pinned patch')
    return rows


def verify_sdk(sdk, mod_root=ROOT):
    lock = json.loads((mod_root / 'sdk.lock').read_text(encoding='utf-8'))
    if lock.get('commit') != SDK_COMMIT or lock.get('public_api') != '1.42':
        raise ValueError('Space Voyages SDK lock differs from the reviewed official SDK 1.42 pin')
    checkout = sdk.parent
    actual = subprocess.check_output(['git', '-C', str(checkout), 'rev-parse', 'HEAD'], text=True).strip()
    if actual != SDK_COMMIT:
        raise ValueError('SDK checkout does not match the pinned official commit')
    clean = subprocess.run(['git', '-C', str(checkout), 'diff', '--quiet', 'HEAD', '--', 'sdk'], check=False)
    if clean.returncode:
        raise ValueError('Pinned official SDK source has local changes')
    header = (sdk / 'include/openrac/openrac_mod.h').read_text(encoding='utf-8')
    if not re.search(r'^#define OPENRAC_MOD_API_MINOR 42\s*$', header, re.MULTILINE):
        raise ValueError('Pinned SDK does not expose public interface 1.42')


def union_bindings(original, destination, rows):
    destination.mkdir()
    for source in sorted(original.glob('*.ids.lock')):
        shutil.copyfile(source, destination / source.name)
    target = destination / 'rac1.ids.lock'
    if not target.is_file():
        raise ValueError('Official SDK is missing its R&C1 hook table')
    raw = target.read_bytes()
    official_ids = {line.split(b'\t', 1)[0].decode('utf-8') for line in raw.splitlines() if line and not line.startswith(b'#')}
    if official_ids & rows.keys():
        raise ValueError('Private hooks are already official; this scoped compatibility checker must be reviewed')
    target.write_bytes(raw + (b'' if raw.endswith(b'\n') else b'\n') +
                       ''.join(rows[name] + '\n' for name in sorted(rows)).encode('utf-8'))


def validate(manifest_path, sdk, mod_root=ROOT):
    verify_sdk(sdk, mod_root)
    rows = private_rows(mod_root)
    spec = importlib.util.spec_from_file_location('openrac_space_manifest_schema', sdk / 'tools/package_mod.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    if manifest.get('id') != 'space-voyages' or set(manifest.get('games', {})) != {'rac1'}:
        raise ValueError('This checker is scoped to the Space Voyages R&C1 manifest')
    stock_names = module.hook_names('rac1', sdk / 'bindings')
    if stock_names is None:
        raise ValueError('Official R&C1 hook catalogue is unavailable')
    with tempfile.TemporaryDirectory(prefix='space-voyages-manifest-') as temporary:
        bindings = Path(temporary) / 'bindings'
        union_bindings(sdk / 'bindings', bindings, rows)
        errors = module.check_manifest(manifest, root=manifest_path.parent, bindings=bindings)
        if errors:
            raise ValueError('Upstream manifest validation failed:\n' + '\n'.join(errors))
    unknown_to_stock = set(manifest.get('hooks', [])) - stock_names
    if unknown_to_stock != PRIVATE_ROWS.keys():
        raise ValueError('Manifest must declare exactly the two reviewed private stable hook IDs and no other non-stock hook')
    return {'verified': True, 'official_sdk_commit': SDK_COMMIT, 'schema_checker': 'upstream package_mod.check_manifest',
            'private_hooks': sorted(rows), 'private_client_commit': CLIENT_COMMIT,
            'private_patch_sha256': PATCH_SHA256, 'stock_client_compatible': False,
            'scope': 'Manifest schema plus exact pinned private hook union; runtime still requires the separate scene/audio transport.'}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdk', required=True, type=Path, help='sdk/ inside the clean pinned official OpenRAC checkout')
    parser.add_argument('--manifest', required=True, type=Path, help='CMake-generated mod manifest; plugin files must exist alongside')
    args = parser.parse_args(argv)
    try:
        print(json.dumps(validate(args.manifest.resolve(), args.sdk.resolve()), indent=2))
        return 0
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        parser.exit(1, 'Space Voyages manifest compatibility check failed: ' + str(error) + '\n')


if __name__ == '__main__':
    raise SystemExit(main())
