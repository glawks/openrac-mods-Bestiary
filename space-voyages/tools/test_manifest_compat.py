"""No game data: exact private hook scope and upstream manifest rejection contracts."""
import json
import os
from pathlib import Path
import tempfile
import unittest

import check_manifest_compat as compat


class ScopedBindings(unittest.TestCase):
    def test_patch_contains_only_the_two_reviewed_rows_with_exact_hash(self):
        self.assertEqual(compat.private_rows(), compat.PRIVATE_ROWS)

    def test_union_preserves_official_table_and_appends_only_reviewed_rows(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            original = root / 'official'
            original.mkdir()
            raw = b'# synthetic official table\nrac1.save.request_autosave\tpal:1\tSave\n'
            (original / 'rac1.ids.lock').write_bytes(raw)
            compat.union_bindings(original, root / 'union', compat.PRIVATE_ROWS)
            self.assertEqual((original / 'rac1.ids.lock').read_bytes(), raw)
            result = (root / 'union/rac1.ids.lock').read_text().splitlines()
            self.assertEqual(result[2:], [compat.PRIVATE_ROWS[name] for name in sorted(compat.PRIVATE_ROWS)])
            (original / 'rac1.ids.lock').write_text(compat.PRIVATE_ROWS['rac1.space.transition'] + '\n')
            with self.assertRaisesRegex(ValueError, 'already official'):
                compat.union_bindings(original, root / 'other-union', compat.PRIVATE_ROWS)


@unittest.skipUnless(os.environ.get('SPACE_VOYAGES_SDK'), 'Set SPACE_VOYAGES_SDK for pinned upstream schema integration')
class UpstreamSchema(unittest.TestCase):
    def test_exact_private_hook_union_passes_but_unrelated_hook_and_schema_errors_fail(self):
        sdk = Path(os.environ['SPACE_VOYAGES_SDK']).resolve()
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            manifest = json.loads((compat.ROOT / 'openrac-mod.json').read_text(encoding='utf-8'))
            manifest['plugin'] = {'windows-x86_64': 'space_voyages.dll'}
            (root / 'space_voyages.dll').write_bytes(b'synthetic plugin existence fixture; not a game binary')
            path = root / 'openrac-mod.json'
            path.write_text(json.dumps(manifest), encoding='utf-8')
            self.assertFalse(compat.validate(path, sdk)['stock_client_compatible'])
            manifest['hooks'].append('rac1.unreviewed.fake_hook')
            path.write_text(json.dumps(manifest), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'unreviewed.fake_hook'):
                compat.validate(path, sdk)
            manifest['hooks'].pop()
            manifest['settings'][0]['default'] = 123
            path.write_text(json.dumps(manifest), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'default is not text'):
                compat.validate(path, sdk)


if __name__ == '__main__':
    unittest.main()
