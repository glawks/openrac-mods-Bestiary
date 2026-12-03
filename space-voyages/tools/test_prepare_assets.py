"""Synthetic cache checks. These fixtures contain no game content."""
from __future__ import annotations

import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import prepare_assets as pipeline


def synthetic_pack(root):
    names = ['planet_' + name for _, name in pipeline.build_assets.PLANETS]
    names += list(pipeline.batch_assets.ROOTS) + ['ship_531', 'ship_532', 'ship_533', 'asteroid_0', 'asteroid_1', 'projectile_laser']
    vertices = b''.join(struct.pack('<8f', *row) for row in ((0, 0, 0, 0, 0, 1, 0, 0), (1, 0, 0, 0, 0, 1, 1, 0), (0, 1, 0, 0, 0, 1, 0, 1)))
    (root / 'mesh.vertices.bin').write_bytes(vertices)
    (root / 'mesh.indices.bin').write_bytes(struct.pack('<3I', 0, 1, 2))
    (root / 'texture.rgba.bin').write_bytes(b'\xff' * 4)
    entries = []
    rows = []
    for name in names:
        entry = {'id': name, 'vertices': 'mesh.vertices.bin', 'indices': 'mesh.indices.bin',
                 'rgba': 'texture.rgba.bin', 'width': 1, 'height': 1, 'vertex_stride': 32,
                 'vertex_count': 3, 'index_count': 3, 'wrap_s': 10497, 'wrap_t': 10497, 'alpha_mode': 'OPAQUE'}
        if name in pipeline.batch_assets.ROOTS:
            entry['assembly'] = name
        entries.append(entry)
        rows.append(' '.join(str(entry[key]) for key in ('id', 'vertices', 'indices', 'rgba', 'width', 'height', 'vertex_stride', 'wrap_s', 'wrap_t', 'alpha_mode')))
    pipeline.write_json(root / 'assets.json', {'format': 1, 'region': 'pal', 'full_galaxy': True, 'batched': True, 'assets': entries})
    (root / 'assets.tsv').write_text('\n'.join(rows) + '\n', encoding='ascii')
    for name, size in (('font.rgba.bin', 256*128*4), ('radar.rgba.bin', 128*128*4), ('health.indices.bin', 128*128),
                       ('health.palette.rgba.bin', 1024), ('flame.rgba.bin', 32*32*4)):
        (root / name).write_bytes(bytes(size))
    (root / 'font.tsv').write_text('256 128\n' + '0 0 0 0 1\n' * 232)
    for name in ('flight-effects.tsv', 'weapons.tsv'):
        (root / name).write_text('format 1\n')
    (root / 'sound.pcm.bin').write_bytes(b'\1\0' * 4)
    (root / 'audio.tsv').write_text('format 1\n' + ''.join(f'clip {role} sound.pcm.bin 48000 1 4 0 0\n' for role in pipeline.audio_assets.ROLES))
    return entries


class CacheTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.entries = synthetic_pack(self.root)

    def tearDown(self):
        self.temporary.cleanup()

    def complete(self):
        pipeline.write_json(self.root / pipeline.MANIFEST, {'schema': 1, 'pipeline_version': 1, 'status': 'complete',
                            'region': 'pal', 'files': pipeline.file_inventory(self.root)})
        pipeline.write_cache_inventory(self.root, pipeline.file_inventory(self.root))
        (self.root / pipeline.READY).write_bytes(b'SVASSET1\npal\n')

    def test_complete_portable_cache_requires_no_iso(self):
        self.complete()
        result = pipeline.verify_cache(self.root, 'pal')
        self.assertEqual((result['destinations'], result['audio_roles']), (18, 13))

    def test_payload_tampering_is_rejected(self):
        self.complete()
        (self.root / 'sound.pcm.bin').write_bytes(b'\0' * 8)
        with self.assertRaisesRegex(ValueError, 'inventory changed'):
            pipeline.verify_cache(self.root)

    def test_native_checksum_inventory_covers_nested_control_names(self):
        nested = self.root / 'audio/asset-manifest.json'
        nested.parent.mkdir()
        nested.write_text('synthetic extra metadata')
        self.complete()
        checksum = (self.root / pipeline.CHECKSUMS).read_bytes()
        self.assertIn(b'  audio/asset-manifest.json\n', checksum)
        self.assertEqual(len(checksum.splitlines()), len(pipeline.file_inventory(self.root)))
        (self.root / pipeline.CHECKSUMS).write_bytes(checksum.replace(b'  assets.json\n', b'  fake.json\n'))
        with self.assertRaisesRegex(ValueError, 'SHA-256 inventory'):
            pipeline.verify_cache(self.root)

    def test_incomplete_or_wrong_region_marker_is_rejected(self):
        self.complete()
        with self.assertRaisesRegex(ValueError, 'mixed-region'):
            pipeline.verify_cache(self.root, 'ntsc')
        (self.root / pipeline.READY).write_bytes(b'SVASSET1\npal\r\n')
        with self.assertRaisesRegex(ValueError, 'completion marker'):
            pipeline.verify_cache(self.root)

    def test_mesh_index_and_nonfinite_components_are_rejected(self):
        (self.root / 'mesh.indices.bin').write_bytes(struct.pack('<3I', 0, 1, 3))
        with self.assertRaisesRegex(ValueError, 'index outside'):
            pipeline.verify_payload(self.root, 'pal')
        (self.root / 'mesh.indices.bin').write_bytes(struct.pack('<3I', 0, 1, 2))
        raw = bytearray((self.root / 'mesh.vertices.bin').read_bytes())
        struct.pack_into('<f', raw, 0, float('nan'))
        (self.root / 'mesh.vertices.bin').write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'Non-finite'):
            pipeline.verify_payload(self.root, 'pal')

    def test_traversal_and_json_tsv_disagreement_are_rejected(self):
        for name in ('../outside', '/absolute', 'C:/outside', 'folder\\outside'):
            with self.assertRaises(ValueError):
                pipeline.checked_file(self.root, name)
        (self.root / 'assets.tsv').write_text((self.root / 'assets.tsv').read_text().replace('planet_veldin ', 'planet_fake ', 1))
        with self.assertRaisesRegex(ValueError, 'JSON/TSV'):
            pipeline.verify_payload(self.root, 'pal')

    def test_existing_cache_is_never_overwritten(self):
        sentinel = self.root / 'keep.txt'
        sentinel.write_text('owned file')
        with self.assertRaisesRegex(ValueError, 'already exists'):
            pipeline.prepare(Path('missing.iso'), 'pal', self.root)
        self.assertEqual(sentinel.read_text(), 'owned file')

    def test_prepare_failure_never_publishes_output(self):
        source = self.root / 'source.iso'
        source.write_bytes(b'local synthetic fixture')
        output = self.root / 'new-cache'
        with patch.object(pipeline, 'verify_vendor', return_value='source-code-hash'), \
             patch.object(pipeline, 'audio_baker', return_value=source), \
             patch.object(pipeline, 'resolve_disc', side_effect=ValueError('bad boot hash')):
            with self.assertRaisesRegex(ValueError, 'bad boot hash'):
                pipeline.prepare(source, 'pal', output)
        self.assertFalse(output.exists())

    def test_mid_build_failure_cleans_stage_without_publishing(self):
        source = self.root / 'source.iso'
        original = b'local synthetic fixture'
        source.write_bytes(original)
        output = self.root / 'new-cache'

        class FakeSource:
            identity = {'label': 'PAL test fixture', 'executable_sha1': 'test-only'}
            def __init__(self, *args):
                pass
            def close(self):
                pass

        def partial_build(argv):
            self.assertFalse(output.exists())
            partial = Path(argv[argv.index('--out') + 1])
            partial.mkdir()
            (partial / 'partial.bin').write_bytes(b'incomplete synthetic output')
            raise ValueError('simulated failure during native assembly')

        with patch.object(pipeline, 'verify_vendor', return_value='source-code-hash'), \
             patch.object(pipeline, 'audio_baker', return_value=source), \
             patch.object(pipeline, 'resolve_disc', return_value=source), \
             patch.object(pipeline.build_assets, 'Source', FakeSource), \
             patch.object(pipeline, 'export_levels', side_effect=lambda iso, region, path: path.mkdir()), \
             patch.object(pipeline.build_assets, 'main', side_effect=partial_build):
            with self.assertRaisesRegex(ValueError, 'simulated failure'):
                pipeline.prepare(source, 'pal', output)
        self.assertFalse(output.exists())
        self.assertEqual(list(self.root.glob('.new-cache.preparing-*')), [])
        self.assertEqual(source.read_bytes(), original)

    def test_installed_layout_disc_discovery_is_bounded_to_given_root(self):
        image = self.root / 'active/rac1/data/iso_data/rac1/disc.iso'
        image.parent.mkdir(parents=True)
        image.write_bytes(b'synthetic')
        self.assertEqual(pipeline.disc_candidates(self.root), [image.resolve()])


if __name__ == '__main__':
    unittest.main()
