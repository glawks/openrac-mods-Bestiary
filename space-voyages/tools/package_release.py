#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build deterministic, audited Space Voyages code-only runtime/source archives.

  python tools/package_release.py --build-package build/package/space_voyages \
      --helper-dir build/helper/windows-x86_64 --out dist/space-voyages

The output directory must be new. No game installation, local cache or QA
directory is read. ZIP timestamps/order/permissions are fixed, so identical
input bytes produce identical artifacts. --verify checks an existing archive.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import posixpath
import re
import struct
import tempfile
from urllib.parse import unquote, urlsplit
import zipfile
import zlib

VERSION = '0.9.0-preview.3'
MOD_ID = 'space-voyages'
SDK_COMMIT = '77eb8339821ed5ad9ee2fabf0d81b83b970126b4'
SDK_API = '1.42'
STOCK_HOOKS = frozenset(('rac1.ship.travel_to', 'rac1.ship.init_transition', 'rac1.save.request_autosave'))
SDK_METADATA = {'repository': 'https://github.com/OpenRAC/OpenRAC', 'commit': SDK_COMMIT, 'interface': SDK_API}
VALIDATION_SCOPE = 'Stock manifest and code-only archive audit; no runtime or gameplay verification.'
MOD_ROOT = Path(__file__).resolve().parents[1]
DLL = 'lib/windows-x86_64/space_voyages.dll'
HELPER = 'tools/windows-x86_64/space-voyages-assets.exe'
HELPER_ROOT = 'tools/windows-x86_64/'
HELPER_INTERNAL = HELPER_ROOT + '_internal/'
HELPER_BAKER = HELPER_INTERNAL + 'space_native_audio_bake.exe'
HELPER_DISTRIBUTION = {'mode': 'onedir', 'contents_directory': '_internal', 'upx': False}
VENDOR = 'tools/vendor/openrac/'
AUDIT = 'RELEASE-AUDIT.json'
SUMS = 'SHA256SUMS'
STAMP = (2026, 1, 1, 0, 0, 0)
FORBIDDEN_SUFFIXES = {'.bin', '.rgba', '.png', '.glb', '.gltf', '.wav', '.pcm', '.vag', '.iso', '.chd', '.dmp',
                      '.sav', '.srm', '.ps2', '.mcd', '.moddata', '.pdb', '.obj', '.lib', '.a', '.pyc', '.zip'}
TEXT_SUFFIXES = {'.md', '.txt', '.py', '.cpp', '.hpp', '.h', '.c', '.inc', '.json', '.tsv', '.yml', '.lock'}
FORBIDDEN_PARTS = {'.git', '.qa', '__pycache__', 'engine', 'support', 'native-levels', 'local-assets',
                   'native-assets', 'saves', 'cards', 'memcard', 'official-client', 'client-bridge-tests'}
FORBIDDEN_NAMES = {'cache-ready.txt', 'cache-inventory.sha256', 'asset-manifest.json', 'inventory.json', 'provenance.json',
                   'native-ready.txt', 'native-inventory.sha256', 'space-scene.patch', 'prepare_client.py',
                   'check_manifest_compat.py', 'test_manifest_compat.py'}
DOCS = ('README.md', 'LICENSE', 'CHANGELOG.md', 'sdk.lock', 'docs/QUICKSTART.md', 'docs/OFFICIAL_SDK.md',
        'docs/ASSET_PREPARATION.md', 'docs/SDK42.md', 'docs/SHIP_PROVIDERS.md', 'docs/API.md',
        'docs/CUSTOM_DESTINATIONS.md', 'docs/VELDIN_GARAGE.md', 'docs/ASSETS.md', 'docs/AUDIO.md',
        'docs/VALIDATION.md', 'docs/validation/stock-sdk42.json', 'docs/validation/sdk42-2026-12-03.json',
        'docs/validation/official-sdk-2026-11-22.json')
HEADERS = tuple('include/' + n for n in ('space_voyages_api.h', 'space_voyages_bridge.h', 'space_voyages_ships.h',
                                        'openrac_veldin_campaign_v1.h', 'openrac_veldin_campaign_v2.h', 'openrac_veldin_garage_v1.h'))
EXAMPLES = tuple('examples/ship-provider/' + n for n in ('CMakeLists.txt', 'LICENSE', 'openrac-mod.json', 'provider.c', 'README.md'))
TOOLS = tuple('tools/' + n for n in (
    'asset_formats.py', 'asteroid_assets.py', 'audio_assets.py', 'batch_assets.py', 'build_assets.py',
    'flight_effects_assets.py', 'station_assets.py', 'weapon_assets.py', 'verify_assets.py', 'prepare_assets.py',
    'freeze_assets.py', 'vendor_openrac.py', 'package_release.py', 'native_sdk_assets.py', 'test_native_sdk_assets.py', 'requirements-assets-build.txt',
    'audio_bake/CMakeLists.txt', 'audio_bake/main.cpp', 'test_asset_formats.py', 'test_asteroid_assets.py',
    'test_audio_assets.py', 'test_audio_distance_assets.py', 'test_batch_assets.py', 'test_flight_effects_assets.py',
    'test_prepare_assets.py', 'test_region_assets.py', 'test_station_assets.py', 'test_weapon_assets.py', 'test_package_release.py'))
SRC_NAMES = '''
asset_inventory.cpp asset_inventory.hpp asset_preparation.cpp asset_preparation.hpp assets.cpp assets.hpp
asteroid_contacts.cpp asteroid_contacts.hpp asteroid_field.cpp asteroid_field.hpp asteroid_hit_flash.hpp
asteroid_renderer.cpp asteroid_renderer.hpp boarding_timeline.hpp campaign_progress.cpp campaign_progress.hpp
catalog.cpp catalog.hpp client_api.hpp control_labels.hpp control_text.hpp destination_client.cpp destination_client.hpp
destination_gateway.cpp destination_gateway.hpp destination_route.hpp diagnostic_pilot.hpp diagnostic_scene_control.hpp
disc_binding.hpp flight.cpp flight.hpp flight_presentation.hpp garage_bridge.cpp garage_bridge.hpp
garage_destination_adapter.hpp garage_provider.hpp gl_api.hpp health_meter.hpp hud_text.hpp input_adapter.hpp math.hpp
mod.cpp native_ship_menus.hpp official_assets.cpp official_assets.hpp official_audio.cpp official_audio.hpp
official_renderer.cpp official_renderer.hpp official_travel.cpp official_travel.hpp
projectile_renderer.cpp projectile_renderer.hpp registered_destination.hpp
render_math.hpp renderer.cpp renderer.hpp reticle.hpp scene_audio.cpp scene_audio.hpp scene_audio_sdk.hpp sdk_services.hpp
ship_damage.cpp ship_damage.hpp ship_effects.cpp ship_effects.hpp ship_identity.hpp ship_pause.hpp ship_preference.hpp
ship_registry.cpp ship_registry.hpp space_combat.cpp space_combat.hpp travel_policy.hpp voyage.cpp voyage.hpp waypoint.hpp
'''.split()
TEST_NAMES = '''
asset_inventory_test.cpp asset_preparation_test.cpp assets_test.cpp asteroid_contacts_test.cpp asteroid_field_test.cpp
asteroid_renderer_test.cpp asteroid_voyage_test.cpp audio_assets_test.cpp boarding_timeline_test.cpp campaign_progress_test.cpp
campaign_progress_v2_test.cpp client_fixture.hpp control_text_test.cpp destination_client_test.cpp destination_gateway_test.cpp
destination_route_test.cpp diagnostic_pilot_test.cpp diagnostic_scene_control_test.cpp disc_binding_test.cpp effect_assets_test.cpp
flight_test.cpp garage_bridge_test.cpp garage_provider_fixture.c health_meter_test.cpp input_adapter_test.cpp native_ship_menus_test.cpp
official_audio_test.cpp official_renderer_test.cpp official_travel_test.cpp
presentation_test.cpp projectile_renderer_test.cpp render_math_test.cpp renderer_test.cpp reticle_test.cpp scene_audio_sdk_test.cpp
scene_audio_test.cpp sdk_bridge_test.cpp sdk_services_test.cpp session_audio_test.cpp session_destination_test.cpp session_test.cpp
ship_damage_test.cpp ship_effects_test.cpp ship_identity_test.cpp ship_preference_test.cpp ship_provider_session.inc ship_registry_test.cpp space_combat_test.cpp
voyage_test.cpp
'''.split()
SOURCE_ONLY = ('.gitattributes', 'CMakeLists.txt', 'openrac-mod.json') + tuple('src/' + n for n in SRC_NAMES) + tuple('tests/' + n for n in TEST_NAMES)
LICENSE_FILES = (
    'OpenRAC-GPL-3.0.txt', 'OpenRAC-editor-MIT.txt', 'Python.txt', 'Pillow-LICENSE', 'PyInstaller-COPYING.txt',
    'pyinstaller-hooks-contrib-LICENSE', 'altgraph-LICENSE', 'packaging-LICENSE', 'packaging-LICENSE.APACHE',
    'packaging-LICENSE.BSD', 'pefile-LICENSE', 'pywin32-ctypes-LICENSE.txt')
HELPER_NATIVE_FILES = frozenset('''
python312.dll python3.dll VCRUNTIME140.dll VCRUNTIME140_1.dll MSVCP140.dll
libcrypto-3.dll libssl-3.dll libcrypto-3-x64.dll libssl-3-x64.dll ucrtbase.dll space_native_audio_bake.exe
_asyncio.pyd _bz2.pyd _ctypes.pyd _decimal.pyd _elementtree.pyd _hashlib.pyd _lzma.pyd
_multiprocessing.pyd _overlapped.pyd _queue.pyd _socket.pyd _ssl.pyd _uuid.pyd _wmi.pyd
pyexpat.pyd select.pyd unicodedata.pyd winsound.pyd
api-ms-win-core-console-l1-1-0.dll api-ms-win-core-datetime-l1-1-0.dll api-ms-win-core-debug-l1-1-0.dll
api-ms-win-core-errorhandling-l1-1-0.dll api-ms-win-core-fibers-l1-1-0.dll api-ms-win-core-fibers-l1-1-1.dll
api-ms-win-core-file-l1-1-0.dll api-ms-win-core-file-l1-2-0.dll api-ms-win-core-file-l2-1-0.dll
api-ms-win-core-handle-l1-1-0.dll api-ms-win-core-heap-l1-1-0.dll api-ms-win-core-interlocked-l1-1-0.dll
api-ms-win-core-kernel32-legacy-l1-1-1.dll api-ms-win-core-libraryloader-l1-1-0.dll
api-ms-win-core-localization-l1-2-0.dll api-ms-win-core-memory-l1-1-0.dll api-ms-win-core-namedpipe-l1-1-0.dll
api-ms-win-core-processenvironment-l1-1-0.dll api-ms-win-core-processthreads-l1-1-0.dll
api-ms-win-core-processthreads-l1-1-1.dll api-ms-win-core-profile-l1-1-0.dll api-ms-win-core-rtlsupport-l1-1-0.dll
api-ms-win-core-string-l1-1-0.dll api-ms-win-core-synch-l1-1-0.dll api-ms-win-core-synch-l1-2-0.dll
api-ms-win-core-sysinfo-l1-1-0.dll api-ms-win-core-sysinfo-l1-2-0.dll api-ms-win-core-timezone-l1-1-0.dll
api-ms-win-core-util-l1-1-0.dll api-ms-win-crt-conio-l1-1-0.dll api-ms-win-crt-convert-l1-1-0.dll
api-ms-win-crt-environment-l1-1-0.dll api-ms-win-crt-filesystem-l1-1-0.dll api-ms-win-crt-heap-l1-1-0.dll
api-ms-win-crt-locale-l1-1-0.dll api-ms-win-crt-math-l1-1-0.dll api-ms-win-crt-process-l1-1-0.dll
api-ms-win-crt-runtime-l1-1-0.dll api-ms-win-crt-stdio-l1-1-0.dll api-ms-win-crt-string-l1-1-0.dll
api-ms-win-crt-time-l1-1-0.dll api-ms-win-crt-utility-l1-1-0.dll
'''.split()) | frozenset('PIL/' + name + '.cp312-win_amd64.pyd' for name in (
    '_avif', '_imaging', '_imagingcms', '_imagingft', '_imagingmath', '_imagingmorph', '_imagingtk', '_webp'))
NATIVE_SUFFIXES = {'.dll', '.exe', '.pyd'}


def encoded(value):
    return (json.dumps(value, indent=2, sort_keys=True, ensure_ascii=True) + '\n').encode('utf-8')


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def safe_name(name):
    path = PurePosixPath(name)
    if not name or name.startswith('/') or '\\' in name or ':' in name or '..' in path.parts or path.as_posix() != name:
        raise ValueError('Unsafe archive path: ' + name)
    return path


def read_file(root, relative):
    safe_name(relative)
    original = root / relative
    path = original.resolve()
    if original.is_symlink() or not path.is_relative_to(root.resolve()) or not path.is_file():
        raise ValueError('Missing or aliased allowlisted source file: ' + relative)
    before = path.stat()
    raw = path.read_bytes()
    after = path.stat()
    if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
        raise ValueError('Input changed while packaging: ' + relative)
    return raw


def pe_x64(raw, dll):
    if len(raw) < 128 or raw[:2] != b'MZ':
        raise ValueError('Expected an x64 Windows PE executable/library')
    at = struct.unpack_from('<I', raw, 0x3c)[0]
    if at + 24 > len(raw) or raw[at:at + 4] != b'PE\0\0':
        raise ValueError('Invalid Windows PE header')
    machine = struct.unpack_from('<H', raw, at + 4)[0]
    characteristics = struct.unpack_from('<H', raw, at + 22)[0]
    if machine != 0x8664 or bool(characteristics & 0x2000) != dll:
        raise ValueError('Expected the exact x64 DLL/EXE binary kind')


def unpacked_pe(raw, dll):
    pe_x64(raw, dll)
    at = struct.unpack_from('<I', raw, 0x3c)[0]
    count = struct.unpack_from('<H', raw, at + 6)[0]
    sections = at + 24 + struct.unpack_from('<H', raw, at + 20)[0]
    if count > 96 or sections + count * 40 > len(raw):
        raise ValueError('Invalid native PE section bounds')
    for offset in range(sections, sections + count * 40, 40):
        name = raw[offset:offset + 8].rstrip(b'\0').upper()
        if name.startswith((b'UPX', b'.UPX')):
            raise ValueError('UPX-packed native code is forbidden')


def frozen_entries(raw):
    """Bounded audit of PyInstaller's documented CArchive cookie/TOC, without executing it.

    Field layouts follow PyInstaller/archive/readers.py (GPL-2.0-or-later with
    bootloader exception; its complete notice ships in LICENSES/).
    """
    magic = b'MEI\014\013\012\013\016'
    cookie = raw.rfind(magic)
    cookie_size = struct.calcsize('!8sIIII64s')
    if cookie < 0 or cookie + cookie_size > len(raw):
        raise ValueError('Helper is not a complete frozen Python preparer')
    _, length, toc_offset, toc_size, python_version, library = struct.unpack_from('!8sIIII64s', raw, cookie)
    start = cookie + cookie_size - length
    if start < 0 or not library.rstrip(b'\0') or python_version != 312 or toc_offset + toc_size > length - cookie_size:
        raise ValueError('Invalid frozen-helper archive bounds/version')
    end = start + toc_offset + toc_size
    cursor = start + toc_offset
    entries = {}
    while cursor < end:
        if cursor + 18 > end:
            raise ValueError('Truncated frozen-helper table')
        size, offset, stored, expanded, compressed, kind = struct.unpack_from('!IIIIBc', raw, cursor)
        if size < 19 or cursor + size > end or offset + stored > toc_offset or expanded > 128 * 1024 * 1024 or compressed not in (0, 1):
            raise ValueError('Invalid frozen-helper entry bounds')
        name = raw[cursor + 18:cursor + size].rstrip(b'\0').decode('utf-8').replace('\\', '/')
        cursor += size
        if kind == b'o':
            continue
        safe_name(name)
        if name in entries:
            raise ValueError('Duplicate frozen-helper member')
        entries[name] = (start + offset, stored, expanded, compressed)
    if cursor != end:
        raise ValueError('Invalid frozen-helper table end')

    def extract(name):
        at, stored, expanded, compressed = entries[name]
        blob = raw[at:at + stored]
        if compressed:
            decoder = zlib.decompressobj()
            blob = decoder.decompress(blob, expanded + 1)
            if not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:
                raise ValueError('Invalid frozen-helper compressed member')
        if len(blob) != expanded:
            raise ValueError('Frozen-helper member length differs')
        return blob
    return entries, extract


def vendor_entries(mod_root):
    manifest_raw = read_file(mod_root, VENDOR + 'UPSTREAM.json')
    manifest = json.loads(manifest_raw)
    if manifest.get('schema') != 1 or manifest.get('project') != 'OpenRAC' or not manifest.get('files'):
        raise ValueError('Missing audited OpenRAC source manifest')
    entries = {VENDOR + 'UPSTREAM.json': manifest_raw, VENDOR + 'STANDALONE': read_file(mod_root, VENDOR + 'STANDALONE')}
    for relative, expected in manifest['files'].items():
        raw = read_file(mod_root, VENDOR + relative)
        if len(raw) != expected['bytes'] or digest(raw) != expected['sha256']:
            raise ValueError('Vendored corresponding source changed: ' + relative)
        entries[VENDOR + relative] = raw
    required = ('COPYING', 'LICENSE.md', 'THIRD_PARTY_NOTICES.md', 'editor/LICENSE', 'port/audio/spu.cpp',
                'port/audio/sound_player.cpp', 'editor/disc.py', 'editor/port.py')
    if any(VENDOR + name not in entries for name in required):
        raise ValueError('Incomplete vendored corresponding source/licenses')
    return entries


def audit_helper(files, vendor, build_info):
    if build_info.get('schema') != 2 or not str(build_info.get('python', '')).startswith('3.12.'):
        raise ValueError('Unsupported helper build-info schema/Python runtime')
    if build_info.get('distribution') != HELPER_DISTRIBUTION:
        raise ValueError('Expected the unpacked onedir helper with UPX disabled')
    if build_info.get('packages', {}).get('Pillow') != '13.0.0' or build_info.get('packages', {}).get('PyInstaller') != '6.21.0':
        raise ValueError('Helper build dependencies differ from the pinned build recipe')
    expected_vendor = {HELPER_INTERNAL + name.removeprefix('tools/'): blob for name, blob in vendor.items()}
    actual_vendor = {name for name in files if name.startswith(HELPER_INTERNAL + 'vendor/')}
    if actual_vendor != expected_vendor.keys():
        raise ValueError('Unpacked helper source allowlist differs from the corresponding source')
    for name, blob in expected_vendor.items():
        if files[name] != blob:
            raise ValueError('Frozen/source vendor mismatch: ' + name)
    fixed = {HELPER, HELPER_ROOT + 'build-info.json', HELPER_INTERNAL + 'base_library.zip'}
    fixed |= {HELPER_ROOT + 'LICENSES/' + name for name in LICENSE_FILES}
    allowed = fixed | expected_vendor.keys() | {HELPER_INTERNAL + name for name in HELPER_NATIVE_FILES}
    if files.keys() - allowed or fixed - files.keys():
        raise ValueError('Helper directory contains missing or unexpected files: ' + str(sorted((files.keys() - allowed) | (fixed - files.keys()))))
    if any(b'\0' in files[HELPER_ROOT + 'LICENSES/' + name] for name in LICENSE_FILES):
        raise ValueError('Binary data disguised as an unpacked helper license')
    required = {HELPER_INTERNAL + name for name in ('python312.dll', 'PIL/_imaging.cp312-win_amd64.pyd', 'space_native_audio_bake.exe')}
    if required - files.keys():
        raise ValueError('Incomplete unpacked helper native dependencies')
    payloads = {name.removeprefix(HELPER_ROOT): raw for name, raw in files.items() if name != HELPER_ROOT + 'build-info.json'}
    if build_info.get('files') != inventory(payloads):
        raise ValueError('Unpacked helper build-info file inventory differs')
    native = {name for name in files if PurePosixPath(name).suffix.lower() in NATIVE_SUFFIXES}
    for name in native:
        unpacked_pe(files[name], dll=not name.endswith('.exe'))
        if name != HELPER and b'MEI\014\013\012\013\016' in files[name]:
            raise ValueError('Unexpected frozen archive inside a separate native helper file: ' + name)
    raw = files[HELPER]
    members, extract = frozen_entries(raw)
    for name in members:
        blob = extract(name)
        if PurePosixPath(name).suffix.lower() in NATIVE_SUFFIXES or blob.startswith((b'MZ', b'\x7fELF')):
            raise ValueError('Embedded native code is forbidden in the unpacked helper: ' + name)
        if name not in ('PYZ.pyz', 'struct', 'prepare_assets', 'pyiboot01_bootstrap', 'pyi_rth_inspect',
                        'pyimod01_archive', 'pyimod02_importers', 'pyimod03_ctypes', 'pyimod04_pywin32'):
            raise ValueError('Unexpected resource inside the unpacked helper launcher: ' + name)
    for name in ('prepare_assets', 'PYZ.pyz'):
        if name not in members:
            raise ValueError('Incomplete unpacked helper launcher: ' + name)
    with zipfile.ZipFile(io.BytesIO(files[HELPER_INTERNAL + 'base_library.zip'])) as standard_library:
        if len(standard_library.namelist()) != len(set(standard_library.namelist())):
            raise ValueError('Duplicate standard-library resources')
        if sum(info.file_size for info in standard_library.infolist()) > 128 * 1024 * 1024:
            raise ValueError('Excessive standard-library resources')
        for name in standard_library.namelist():
            safe_name(name)
            if not name.endswith('.pyc') or standard_library.read(name).startswith((b'MZ', b'\x7fELF')):
                raise ValueError('Unexpected non-code standard-library resource: ' + name)
    return {'sha256': digest(raw), 'bytes': sum(map(len, files.values())), 'distribution': HELPER_DISTRIBUTION,
            'distribution_sha256': digest(encoded(inventory(payloads))), 'visible_native_files': sorted(native),
            'launcher_embedded_members': len(members), 'embedded_native_files': 0, 'game_asset_files': 0,
            'audio_baker_sha256': digest(files[HELPER_BAKER]),
            'vendor_manifest_sha256': digest(vendor[VENDOR + 'UPSTREAM.json'])}


def helper_entries(helper_dir, vendor, expected_sha=None, expected_tree_sha=None):
    paths = sorted(helper_dir.rglob('*'))
    if any(path.is_symlink() for path in paths):
        raise ValueError('Aliased file/directory in unpacked helper')
    files = {HELPER_ROOT + path.relative_to(helper_dir).as_posix(): read_file(helper_dir, path.relative_to(helper_dir).as_posix())
             for path in paths if path.is_file()}
    info = audit_helper(files, vendor, json.loads(files[HELPER_ROOT + 'build-info.json']))
    if expected_sha and info['sha256'] != expected_sha.lower():
        raise ValueError('Frozen helper does not match the explicitly pinned SHA-256')
    if expected_tree_sha and info['distribution_sha256'] != expected_tree_sha.lower():
        raise ValueError('Unpacked helper does not match the explicitly pinned distribution SHA-256')
    return files, info


def inventory(entries):
    return {name: {'bytes': len(raw), 'sha256': digest(raw)} for name, raw in sorted(entries.items())}


def checksums(entries):
    return ''.join(f'{digest(raw)}  {name}\n' for name, raw in sorted(entries.items())).encode('utf-8')


def include_closure(entries):
    """Every quoted C/C++ include must resolve inside the archive or the official SDK."""
    count = 0
    roots = ('.', 'src', 'include', 'tests', 'tools/vendor/openrac/port')
    for name, raw in entries.items():
        if PurePosixPath(name).suffix.lower() not in ('.c', '.cpp', '.h', '.hpp', '.inc'):
            continue
        for include in re.findall(rb'^\s*#\s*include\s*"([^"\r\n]+)"', raw, re.MULTILINE):
            target = include.decode('utf-8')
            if target.startswith('openrac/'):
                continue  # explicit external build dependency: the pinned official SDK
            search = (str(PurePosixPath(name).parent), *roots)
            candidates = [posixpath.normpath(posixpath.join(folder, target)) for folder in search]
            if not any(candidate in entries for candidate in candidates):
                raise ValueError(f'Corresponding source omits quoted include: {name} -> {target}')
            count += 1
    return count


def readme_links(entries):
    return markdown_links(entries, ('README.md',))


def markdown_links(entries, documents=None):
    count = 0
    # Vendored upstream license references describe that upstream repository;
    # they are preserved verbatim. Check all authored user/developer guides.
    if documents is None:
        documents = [n for n in entries if n.endswith('.md') and not n.startswith((VENDOR, HELPER_INTERNAL + 'vendor/'))
                     and not n.startswith('tools/windows-x86_64/LICENSES/')]
    for document in documents:
        try:
            guide = entries[document].decode('utf-8')
        except UnicodeDecodeError as error:
            raise ValueError('Guide must be UTF-8: ' + document) from error
        for target in re.findall(r'(?<!!)\[[^\]]+\]\(([^)]+)\)', guide):
            target = target.strip('<>')
            link = urlsplit(target)
            if link.scheme or link.netloc or not link.path:
                continue
            relative = posixpath.normpath(posixpath.join(str(PurePosixPath(document).parent), unquote(link.path)))
            safe_name(relative)
            if relative not in entries and not any(name.startswith(relative.rstrip('/') + '/') for name in entries):
                raise ValueError(f'Guide/README link is absent from the archive: {document} -> {relative}')
            count += 1
    return count


def stock_manifest(manifest, kind):
    """Certify only the reviewed stock manifest, never gameplay compatibility."""
    if (manifest.get('format'), manifest.get('id'), manifest.get('version'), manifest.get('api')) != (
            2, MOD_ID, VERSION, SDK_API):
        raise ValueError(f'Expected the reviewed Space Voyages {VERSION} stock-API {SDK_API} manifest')
    hooks = manifest.get('hooks')
    if not isinstance(hooks, list) or not all(isinstance(hook, str) for hook in hooks) or len(hooks) != len(STOCK_HOOKS) or set(hooks) != STOCK_HOOKS:
        raise ValueError('Stock manifest must declare exactly the three reviewed official named hooks')
    if manifest.get('games') != {'rac1': ['pal']} or 'vulkan_queue' in manifest or 'assets' in manifest:
        raise ValueError('Expected the stock R&C1 PAL manifest without private Vulkan transport or bundled assets')
    if kind == 'runtime' and manifest.get('plugin') != {'windows-x86_64': DLL}:
        raise ValueError('Expected the standalone Windows DLL manifest without bundled assets')
    return {'api': SDK_API, 'hooks': sorted(STOCK_HOOKS)}


def audit_entries(entries, kind):
    helper_files = {name: raw for name, raw in entries.items() if name.startswith(HELPER_ROOT)} if kind == 'runtime' else {}
    if kind == 'runtime':
        vendor = {name: raw for name, raw in entries.items() if name.startswith(VENDOR)}
        audit_helper(helper_files, vendor, json.loads(helper_files[HELPER_ROOT + 'build-info.json']))
    allowed_binaries = ({DLL} | {name for name in helper_files if PurePosixPath(name).suffix.lower() in NATIVE_SUFFIXES}) if kind == 'runtime' else set()
    for name, raw in entries.items():
        path = safe_name(name)
        if any(part.lower() in FORBIDDEN_PARTS for part in path.parts) or path.name.lower() in FORBIDDEN_NAMES:
            raise ValueError('Private/cache/game-data path in release: ' + name)
        if name in helper_files:
            continue  # audited against the precise unpacked runtime/source allowlist above
        suffix = path.suffix.lower()
        if suffix in FORBIDDEN_SUFFIXES or '.rgba.' in path.name.lower():
            raise ValueError('Game/built asset extension is forbidden: ' + name)
        if suffix in NATIVE_SUFFIXES:
            if name not in allowed_binaries:
                raise ValueError('Unapproved binary in release: ' + name)
            unpacked_pe(raw, dll=not name.endswith('.exe'))
        elif (suffix not in TEXT_SUFFIXES and path.name not in ('LICENSE', 'COPYING', 'STANDALONE', SUMS, '.gitattributes')
              and name not in {'tools/windows-x86_64/LICENSES/' + license_name for license_name in LICENSE_FILES}):
            raise ValueError('File is outside the release text/source allowlist: ' + name)
        elif b'\0' in raw:
            raise ValueError('Binary data disguised as source/text: ' + name)
    binaries = {name for name in entries if PurePosixPath(name).suffix.lower() in NATIVE_SUFFIXES}
    if binaries != allowed_binaries:
        raise ValueError('Release binary set is incomplete')
    manifest = stock_manifest(json.loads(entries['openrac-mod.json']), kind)
    return {'files': len(entries), 'bytes': sum(map(len, entries.values())),
            'extensions': dict(sorted(Counter(PurePosixPath(name).suffix.lower() or '[none]' for name in entries).items())),
            'binaries': sorted(binaries), 'game_asset_files': 0, 'stock_manifest': manifest,
            'quoted_include_references': include_closure(entries), 'readme_local_links': readme_links(entries),
            'guide_local_links': markdown_links(entries)}


def with_audit(entries, kind, helper_info=None):
    result = audit_entries(entries, kind)
    report = {'schema': 1, 'id': MOD_ID, 'version': VERSION, 'kind': kind,
              'sdk': SDK_METADATA, 'validation_scope': VALIDATION_SCOPE,
              'game_assets_included': False, 'content_audit': result, 'files': inventory(entries)}
    if helper_info:
        report['helper'] = helper_info
    files = dict(entries)
    files[AUDIT] = encoded(report)
    files[SUMS] = checksums(files)
    return files


def write_zip(path, entries):
    with zipfile.ZipFile(path, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=9, strict_timestamps=True) as archive:
        for name, raw in sorted(entries.items(), key=lambda row: (row[0] != 'openrac-mod.json', row[0])):
            info = zipfile.ZipInfo(name, STAMP)
            info.create_system = 3
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = (0o100755 if name in (DLL, HELPER) else 0o100644) << 16
            archive.writestr(info, raw, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)


def verify_archive(path):
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        if len(names) != len(set(names)) or len(names) != len({name.casefold() for name in names}):
            raise ValueError('Duplicate or colliding archive names')
        if any(i.file_size > 128 * 1024 * 1024 or i.date_time != STAMP for i in archive.infolist()):
            raise ValueError('Noncanonical archive sizes/timestamps')
        entries = {name: archive.read(name) for name in names}
    report = json.loads(entries[AUDIT])
    kind = report.get('kind')
    if kind not in ('runtime', 'source') or report.get('version') != VERSION or report.get('id') != MOD_ID:
        raise ValueError('Unsupported release audit')
    if report.get('sdk') != SDK_METADATA or report.get('validation_scope') != VALIDATION_SCOPE or report.get('game_assets_included') is not False:
        raise ValueError('Release audit must name the exact stock SDK pin and manifest-only validation scope')
    if entries[SUMS] != checksums({n: r for n, r in entries.items() if n != SUMS}):
        raise ValueError('Archive SHA-256 inventory differs')
    payloads = {n: r for n, r in entries.items() if n not in (SUMS, AUDIT)}
    if report['files'] != inventory(payloads) or report['content_audit'] != audit_entries(payloads, kind):
        raise ValueError('Release audit inventory differs')
    if kind == 'runtime':
        vendor = {n: r for n, r in entries.items() if n.startswith(VENDOR)}
        actual = audit_helper({name: raw for name, raw in entries.items() if name.startswith(HELPER_ROOT)}, vendor,
                              json.loads(entries[HELPER_ROOT + 'build-info.json']))
        if report['helper'] != actual:
            raise ValueError('Frozen helper audit differs')
    return {'verified': True, 'kind': kind, 'files': len(entries), 'sha256': digest(path.read_bytes()), 'game_asset_files': 0}


def package(build_package, helper_dir, out, mod_root=MOD_ROOT, expected_helper_sha=None, expected_helper_tree_sha=None):
    out = out.resolve()
    if out.exists():
        raise ValueError('Release output must be a NEW directory')
    manifest_raw = read_file(build_package, 'openrac-mod.json')
    manifest = json.loads(manifest_raw)
    stock_manifest(manifest, 'runtime')
    stock_manifest(json.loads(read_file(mod_root, 'openrac-mod.json')), 'source')
    common = {name: read_file(mod_root, name) for name in DOCS + HEADERS + EXAMPLES + TOOLS}
    vendor = vendor_entries(mod_root)
    common.update(vendor)
    helper, helper_info = helper_entries(helper_dir, vendor, expected_helper_sha, expected_helper_tree_sha)
    runtime = {**common, **helper, 'openrac-mod.json': manifest_raw, DLL: read_file(build_package, DLL)}
    source = {**common, **{name: read_file(mod_root, name) for name in SOURCE_ONLY}}
    runtime = with_audit(runtime, 'runtime', helper_info)
    source = with_audit(source, 'source')
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.' + out.name + '.packaging-', dir=out.parent) as temporary:
        stage = Path(temporary) / 'complete'
        stage.mkdir()
        runtime_name = f'{MOD_ID}-{VERSION}-windows-x86_64.zip'
        source_name = f'{MOD_ID}-{VERSION}-source.zip'
        write_zip(stage / runtime_name, runtime)
        write_zip(stage / source_name, source)
        artifacts = {name: verify_archive(stage / name) for name in (runtime_name, source_name)}
        external = {'schema': 1, 'id': MOD_ID, 'version': VERSION, 'sdk_commit': SDK_COMMIT,
                    'validation_scope': VALIDATION_SCOPE, 'game_assets_included': False, 'helper': helper_info, 'artifacts': artifacts}
        (stage / 'release-audit.json').write_bytes(encoded(external))
        (stage / SUMS).write_bytes(checksums({p.name: p.read_bytes() for p in stage.iterdir() if p.is_file()}))
        if out.exists():
            raise ValueError('Release output appeared while packaging; refusing overwrite')
        stage.rename(out)
    return {'output': str(out), **external}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-package', type=Path, help='CMake-generated package/space_voyages folder')
    parser.add_argument('--helper-dir', type=Path, help='Fresh unpacked helper folder with _internal, LICENSES and build-info.json')
    parser.add_argument('--out', type=Path, help='NEW output directory for runtime/source ZIPs, audit and SHA256SUMS')
    parser.add_argument('--helper-sha256', help='Optional explicit SHA-256 pin for the reviewed unpacked helper launcher')
    parser.add_argument('--helper-tree-sha256', help='Optional SHA-256 pin for the complete unpacked helper file inventory')
    parser.add_argument('--verify', type=Path, help='Audit an existing runtime or source release archive')
    args = parser.parse_args(argv)
    if args.helper_sha256 and not re.fullmatch('[0-9a-fA-F]{64}', args.helper_sha256):
        parser.error('--helper-sha256 must have 64 hexadecimal characters')
    if args.helper_tree_sha256 and not re.fullmatch('[0-9a-fA-F]{64}', args.helper_tree_sha256):
        parser.error('--helper-tree-sha256 must have 64 hexadecimal characters')
    try:
        if args.verify:
            result = verify_archive(args.verify)
        elif args.build_package and args.helper_dir and args.out:
            result = package(args.build_package.resolve(), args.helper_dir.resolve(), args.out,
                             expected_helper_sha=args.helper_sha256, expected_helper_tree_sha=args.helper_tree_sha256)
        else:
            parser.error('provide --build-package, --helper-dir and --out, or --verify')
        print(json.dumps(result, indent=2))
        return 0
    except (OSError, ValueError, KeyError, struct.error, zipfile.BadZipFile) as error:
        parser.exit(1, 'Space Voyages release packaging failed: ' + str(error) + '\n')


if __name__ == '__main__':
    raise SystemExit(main())
