"""Deterministic release/exclusion tests using synthetic PE/code fixtures only."""
from __future__ import annotations

import io
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zipfile

import package_release as release


def pe(dll=False):
    raw = bytearray(256)
    raw[:2] = b'MZ'
    struct.pack_into('<I', raw, 0x3c, 128)
    raw[128:132] = b'PE\0\0'
    struct.pack_into('<H', raw, 132, 0x8664)
    struct.pack_into('<H', raw, 150, 0x2000 if dll else 2)
    return bytes(raw)


def frozen(extra=None):
    entries = {'prepare_assets': b'synthetic compiled-code fixture', 'PYZ.pyz': b'PYZ\0fixture'}
    entries.update(extra or {})
    body = bytearray()
    table = bytearray()
    for name, raw in entries.items():
        name_bytes = name.encode('utf-8') + b'\0'
        table.extend(struct.pack('!IIIIBc', 18 + len(name_bytes), len(body), len(raw), len(raw), 0, b'b') + name_bytes)
        body.extend(raw)
    cookie = struct.pack('!8sIIII64s', b'MEI\014\013\012\013\016', len(body) + len(table) + 88,
                         len(body), len(table), 312, b'python312.dll')
    return pe() + body + table + cookie


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.mod = self.root / 'mod'
        self.build = self.root / 'build'
        self.helper = self.root / 'helper'
        for name in release.DOCS + release.HEADERS + release.EXAMPLES + release.TOOLS + release.SOURCE_ONLY:
            path = self.mod / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b'authored synthetic source/document fixture\n')
        source_files = ('COPYING', 'LICENSE.md', 'THIRD_PARTY_NOTICES.md', 'editor/LICENSE', 'port/audio/spu.cpp',
                        'port/audio/sound_player.cpp', 'editor/disc.py', 'editor/port.py')
        vendor_manifest = {'schema': 1, 'project': 'OpenRAC', 'files': {}}
        for name in source_files:
            path = self.mod / release.VENDOR / name
            path.parent.mkdir(parents=True, exist_ok=True)
            raw = b'synthetic corresponding source\n'
            path.write_bytes(raw)
            vendor_manifest['files'][name] = {'bytes': len(raw), 'sha256': release.digest(raw)}
        (self.mod / release.VENDOR / 'UPSTREAM.json').write_bytes(release.encoded(vendor_manifest))
        (self.mod / release.VENDOR / 'STANDALONE').write_bytes(b'source-only fixture\n')
        vendor = release.vendor_entries(self.mod)
        self.helper.mkdir()
        (self.helper / 'space-voyages-assets.exe').write_bytes(frozen())
        for name, raw in vendor.items():
            path = self.helper / '_internal' / name.removeprefix('tools/')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
        for name in ('python312.dll', 'PIL/_imaging.cp312-win_amd64.pyd', 'space_native_audio_bake.exe'):
            path = self.helper / '_internal' / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(pe(dll=not name.endswith('.exe')))
        with zipfile.ZipFile(self.helper / '_internal/base_library.zip', 'w') as archive:
            archive.writestr('synthetic.pyc', b'not real Python bytecode; no game content')
        (self.helper / 'LICENSES').mkdir()
        for name in release.LICENSE_FILES:
            (self.helper / 'LICENSES' / name).write_bytes(b'synthetic license text fixture\n')
        self.refresh_helper_inventory()
        (self.build / release.DLL).parent.mkdir(parents=True)
        (self.build / release.DLL).write_bytes(pe(dll=True))
        self.manifest = {'format': 2, 'id': release.MOD_ID, 'version': release.VERSION, 'api': release.SDK_API,
                         'hooks': sorted(release.STOCK_HOOKS),
                         'plugin': {'windows-x86_64': release.DLL}, 'games': {'rac1': ['pal']}}
        (self.build / 'openrac-mod.json').write_bytes(release.encoded(self.manifest))
        (self.mod / 'openrac-mod.json').write_bytes(release.encoded(self.manifest))

    def tearDown(self):
        self.temporary.cleanup()

    def refresh_helper_inventory(self):
        files = {path.relative_to(self.helper).as_posix(): path.read_bytes() for path in self.helper.rglob('*')
                 if path.is_file() and path.name != 'build-info.json'}
        (self.helper / 'build-info.json').write_bytes(release.encoded({'schema': 2, 'python': '3.12.0 synthetic',
             'distribution': release.HELPER_DISTRIBUTION, 'files': release.inventory(files),
             'packages': {'Pillow': '13.0.0', 'PyInstaller': '6.21.0'}}))

    def package(self, name='release'):
        out = self.root / name
        release.package(self.build, self.helper, out, mod_root=self.mod)
        return out

    def test_artifacts_are_byte_reproducible_with_complete_corresponding_source(self):
        first = self.package('one')
        second = self.package('two')
        self.assertEqual({p.name: p.read_bytes() for p in first.iterdir()}, {p.name: p.read_bytes() for p in second.iterdir()})
        runtime = next(first.glob('*windows-x86_64.zip'))
        source = next(first.glob('*source.zip'))
        self.assertEqual(release.verify_archive(runtime)['game_asset_files'], 0)
        self.assertEqual(release.verify_archive(source)['kind'], 'source')
        with zipfile.ZipFile(source) as archive:
            self.assertIn('CMakeLists.txt', archive.namelist())
            self.assertIn('tools/audio_bake/main.cpp', archive.namelist())
            for name in ('official_assets', 'official_audio', 'official_renderer', 'official_travel'):
                self.assertIn(f'src/{name}.cpp', archive.namelist())
                self.assertIn(f'src/{name}.hpp', archive.namelist())
            for name in ('official_audio', 'official_renderer', 'official_travel'):
                self.assertIn(f'tests/{name}_test.cpp', archive.namelist())
            self.assertIn('tools/native_sdk_assets.py', archive.namelist())
            self.assertIn('tools/test_native_sdk_assets.py', archive.namelist())
            self.assertIn('docs/validation/stock-sdk42.json', archive.namelist())
            self.assertFalse(any(n.endswith(('.dll', '.exe')) for n in archive.namelist()))
        for path in (runtime, source):
            with zipfile.ZipFile(path) as archive:
                names = archive.namelist()
                self.assertFalse(any('official-client/' in name or 'client-bridge-tests/' in name or
                                     name.endswith(('space-scene.patch', 'prepare_client.py', 'check_manifest_compat.py',
                                                    'test_manifest_compat.py')) for name in names))
                report = json.loads(archive.read(release.AUDIT))
                self.assertEqual(report['sdk'], release.SDK_METADATA)
                self.assertEqual(report['content_audit']['stock_manifest'],
                                 {'api': release.SDK_API, 'hooks': sorted(release.STOCK_HOOKS)})
                self.assertEqual(report['validation_scope'], release.VALIDATION_SCOPE)
                if path == runtime:
                    self.assertIn(release.HELPER_BAKER, names)
                    self.assertIn(release.HELPER_INTERNAL + 'python312.dll', names)
                    self.assertEqual(report['helper']['embedded_native_files'], 0)
                    self.assertEqual(report['helper']['distribution'], release.HELPER_DISTRIBUTION)

    def test_untracked_qa_assets_and_private_sdk_are_never_discovered(self):
        for name in ('native-assets/font.png', 'support/sdk-1.14/openrac_mod.h', '.qa/private.bin', 'src/private_qa.cpp',
                     'tools/official-client/space-scene.patch', 'tools/official-client/prepare_client.py',
                     'tools/official-client/source.json', 'tools/client-bridge-tests/pcm_test.cpp'):
            path = self.mod / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b'do not publish')
        (self.build / 'disc.iso').write_bytes(b'not a real disc')
        out = self.package()
        for path in out.glob('*.zip'):
            with zipfile.ZipFile(path) as archive:
                names = archive.namelist()
                self.assertFalse(any('private_qa' in name or '/sdk-1.14/' in name or name.endswith(('.png', '.iso', '.bin')) for name in names))

    def test_only_exact_x64_binary_names_and_no_asset_extensions_are_allowed(self):
        for name in ('font.rgba.bin', 'ship.glb', 'music.wav', 'disc.iso', 'cards/save.ps2', '.qa/trace.md', 'openrac.exe',
                     'tools/official-client/source.json', 'tools/client-bridge-tests/pcm_test.cpp',
                     'tools/space-scene.patch', 'tools/prepare_client.py', 'tools/check_manifest_compat.py',
                     'native-ready.txt', 'native-inventory.sha256'):
            with self.subTest(name=name), self.assertRaises(ValueError):
                release.audit_entries({name: b'fixture'}, 'source')
        with self.assertRaises(ValueError):
            release.audit_entries({release.DLL: pe(True)}, 'source')
        with self.assertRaisesRegex(ValueError, 'DLL/EXE'):
            release.pe_x64(pe(False), dll=True)

    def test_official_setup_python_and_local_openssl_dll_names_are_packaged(self):
        for suffix in ('', '-x64'):
            with self.subTest(suffix=suffix):
                names = [f'lib{library}-3{suffix}.dll' for library in ('crypto', 'ssl')]
                for name in names:
                    (self.helper / '_internal' / name).write_bytes(pe(dll=True))
                self.refresh_helper_inventory()
                out = self.package('openssl' + suffix)
                with zipfile.ZipFile(next(out.glob('*windows-x86_64.zip'))) as archive:
                    report = json.loads(archive.read(release.AUDIT))
                    for name in names:
                        relative = release.HELPER_INTERNAL + name
                        self.assertEqual(archive.read(relative), pe(dll=True))
                        self.assertIn(relative, report['helper']['visible_native_files'])
                for name in names:
                    (self.helper / '_internal' / name).unlink()
        (self.helper / '_internal/libcrypto-3-unsupported.dll').write_bytes(pe(dll=True))
        self.refresh_helper_inventory()
        with self.assertRaisesRegex(ValueError, 'unexpected files'):
            self.package()

    def test_packed_native_code_hidden_resources_and_unapproved_native_names_are_rejected(self):
        launcher = self.helper / 'space-voyages-assets.exe'
        original = launcher.read_bytes()
        for name in ('space_native_audio_bake.exe', 'hidden_payload'):
            with self.subTest(name=name):
                launcher.write_bytes(frozen({name: pe()}))
                self.refresh_helper_inventory()
                with self.assertRaisesRegex(ValueError, 'Embedded native code'):
                    self.package()
        launcher.write_bytes(original)
        packed = bytearray(pe(dll=True))
        struct.pack_into('<H', packed, 134, 1)
        packed[152:160] = b'UPX0\0\0\0\0'
        native = self.helper / '_internal/python312.dll'
        native.write_bytes(packed)
        self.refresh_helper_inventory()
        with self.assertRaisesRegex(ValueError, 'UPX-packed'):
            self.package()
        native.write_bytes(pe(dll=True))
        rogue = self.helper / '_internal/private-loader.dll'
        rogue.write_bytes(pe(dll=True))
        self.refresh_helper_inventory()
        with self.assertRaisesRegex(ValueError, 'unexpected files'):
            self.package()

    def test_external_native_file_inventory_and_distribution_pins_cover_the_whole_helper(self):
        vendor = release.vendor_entries(self.mod)
        _, before = release.helper_entries(self.helper, vendor)
        native = self.helper / '_internal/python312.dll'
        native.write_bytes(native.read_bytes() + b'changed')
        with self.assertRaisesRegex(ValueError, 'file inventory differs'):
            self.package()
        self.refresh_helper_inventory()
        with self.assertRaisesRegex(ValueError, 'distribution SHA-256'):
            release.package(self.build, self.helper, self.root / 'wrong-tree', self.mod,
                            expected_helper_sha=before['sha256'], expected_helper_tree_sha=before['distribution_sha256'])
        self.assertFalse((self.root / 'wrong-tree').exists())

    def test_code_only_standard_library_and_explicit_onedir_metadata_are_required(self):
        metadata_path = self.helper / 'build-info.json'
        metadata = json.loads(metadata_path.read_bytes())
        metadata['distribution']['mode'] = 'onefile'
        metadata_path.write_bytes(release.encoded(metadata))
        with self.assertRaisesRegex(ValueError, 'unpacked onedir'):
            self.package()
        self.refresh_helper_inventory()
        with zipfile.ZipFile(self.helper / '_internal/base_library.zip', 'w') as archive:
            archive.writestr('synthetic.pyc', pe())
        self.refresh_helper_inventory()
        with self.assertRaisesRegex(ValueError, 'non-code standard-library'):
            self.package()

    def test_corresponding_source_include_closure_and_readme_links(self):
        entries = {'tests/session_test.cpp': b'#include "ship_provider_session.inc"\n#include "openrac/openrac_mod.h"\n'}
        with self.assertRaisesRegex(ValueError, 'omits quoted include'):
            release.include_closure(entries)
        entries['tests/ship_provider_session.inc'] = b'/* synthetic included test */\n'
        self.assertEqual(release.include_closure(entries), 1)
        links = {'README.md': b'[guide](docs/QUICKSTART.md) [provider](examples/ship-provider)'}
        with self.assertRaisesRegex(ValueError, 'README link'):
            release.readme_links(links)
        links.update({'docs/QUICKSTART.md': b'text', 'examples/ship-provider/provider.c': b'code'})
        self.assertEqual(release.readme_links(links), 2)
        links['docs/QUICKSTART.md'] = b'legacy encoding \x97'
        with self.assertRaisesRegex(ValueError, 'UTF-8: docs/QUICKSTART.md'):
            release.markdown_links(links)

    def test_missing_license_unexpected_helper_file_and_wrong_pin_fail_before_publication(self):
        unwanted = self.helper / 'copied-game.png'
        unwanted.write_bytes(b'fixture')
        with self.assertRaisesRegex(ValueError, 'unexpected files'):
            self.package()
        unwanted.unlink()
        with self.assertRaisesRegex(ValueError, 'explicitly pinned'):
            release.package(self.build, self.helper, self.root / 'bad-pin', self.mod, '0' * 64)
        self.assertFalse((self.root / 'bad-pin').exists())

    def test_vendor_changes_and_frozen_source_drift_are_rejected(self):
        path = self.mod / release.VENDOR / 'port/audio/spu.cpp'
        path.write_bytes(b'changed source\n')
        with self.assertRaisesRegex(ValueError, 'corresponding source changed'):
            self.package()
        manifest_path = self.mod / release.VENDOR / 'UPSTREAM.json'
        manifest = json.loads(manifest_path.read_bytes())
        manifest['files']['port/audio/spu.cpp'] = {'bytes': path.stat().st_size, 'sha256': release.digest(path.read_bytes())}
        manifest_path.write_bytes(release.encoded(manifest))
        with self.assertRaisesRegex(ValueError, 'Frozen/source vendor mismatch'):
            self.package()

    def test_manifest_path_escape_and_overwriting_are_rejected(self):
        self.manifest['plugin'] = {'windows-x86_64': '../game.exe'}
        (self.build / 'openrac-mod.json').write_bytes(release.encoded(self.manifest))
        with self.assertRaisesRegex(ValueError, 'standalone Windows'):
            self.package()
        self.manifest['plugin'] = {'windows-x86_64': release.DLL}
        (self.build / 'openrac-mod.json').write_bytes(release.encoded(self.manifest))
        out = self.package()
        with self.assertRaisesRegex(ValueError, 'NEW directory'):
            release.package(self.build, self.helper, out, self.mod)
        with self.assertRaisesRegex(ValueError, 'Unsafe archive'):
            release.safe_name('../game.iso')

    def test_only_exact_stock_api_version_hooks_and_transport_are_packaged(self):
        changes = (
            ('version', '0.9.0-preview.1', 'reviewed Space Voyages'),
            ('api', '1.20', 'stock-API'),
            ('hooks', ['rac1.space.transition', 'rac1.level.initialize_runtime', 'rac1.save.request_autosave'], 'official named hooks'),
            ('hooks', sorted(release.STOCK_HOOKS) + ['rac1.ship.travel_to'], 'official named hooks'),
            ('hooks', sorted(release.STOCK_HOOKS) + ['rac1.private.unreviewed'], 'official named hooks'),
            ('hooks', ['rac1.ship.travel_to', 'rac1.ship.init_transition', None], 'official named hooks'),
            ('vulkan_queue', True, 'private Vulkan transport'),
            ('assets', 'assets', 'bundled assets'),
            ('games', {'rac1': ['ntsc-u']}, 'PAL manifest'),
        )
        for target in (self.build, self.mod):
            path = target / 'openrac-mod.json'
            for key, value, message in changes:
                with self.subTest(target=target.name, key=key, value=value):
                    invalid = {**self.manifest, key: value}
                    path.write_bytes(release.encoded(invalid))
                    with self.assertRaisesRegex(ValueError, message):
                        self.package()
                    self.assertFalse((self.root / 'release').exists())
                    path.write_bytes(release.encoded(self.manifest))

    def test_archive_verification_rejects_rechecksummed_private_manifest_and_false_scope(self):
        path = next(self.package().glob('*windows-x86_64.zip'))
        with zipfile.ZipFile(path) as archive:
            original = {name: archive.read(name) for name in archive.namelist()}
        entries = dict(original)
        manifest = json.loads(entries['openrac-mod.json'])
        manifest['hooks'][0] = 'rac1.space.transition'
        entries['openrac-mod.json'] = release.encoded(manifest)
        report = json.loads(entries[release.AUDIT])
        report['files'] = release.inventory({name: raw for name, raw in entries.items() if name not in (release.AUDIT, release.SUMS)})
        entries[release.AUDIT] = release.encoded(report)
        entries[release.SUMS] = release.checksums({name: raw for name, raw in entries.items() if name != release.SUMS})
        tampered = self.root / 'private-manifest.zip'
        release.write_zip(tampered, entries)
        with self.assertRaisesRegex(ValueError, 'official named hooks'):
            release.verify_archive(tampered)

        entries = dict(original)
        report = json.loads(entries[release.AUDIT])
        report['validation_scope'] = 'Complete stock gameplay compatibility'
        entries[release.AUDIT] = release.encoded(report)
        entries[release.SUMS] = release.checksums({name: raw for name, raw in entries.items() if name != release.SUMS})
        false_scope = self.root / 'false-scope.zip'
        release.write_zip(false_scope, entries)
        with self.assertRaisesRegex(ValueError, 'manifest-only validation scope'):
            release.verify_archive(false_scope)

    def test_tampered_archive_payload_fails_checksum_verification(self):
        out = self.package()
        path = next(out.glob('*windows-x86_64.zip'))
        with zipfile.ZipFile(path) as archive:
            entries = {name: archive.read(name) for name in archive.namelist()}
        entries[release.DLL] += b'changed bytes'
        tampered = self.root / 'tampered.zip'
        release.write_zip(tampered, entries)
        with self.assertRaisesRegex(ValueError, 'SHA-256 inventory'):
            release.verify_archive(tampered)


if __name__ == '__main__':
    unittest.main()
