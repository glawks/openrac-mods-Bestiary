#!/usr/bin/env python3
"""Refresh the source-only OpenRAC subset used by the local asset preparer.

Use the format-4 editor/audio snapshot documented in vendor/openrac/UPSTREAM.json.
No disc, export, generated mesh, texture, recording or decompilation is copied.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil


def vendor(source: Path, destination: Path) -> None:
    if destination.exists():
        raise ValueError('Vendor output must be a new directory')
    selected = []
    for folder in ('editor', 'tools/openrac_common'):
        for path in (source / folder).rglob('*.py'):
            if not path.name.startswith('test_') and '__pycache__' not in path.parts:
                selected.append(path.relative_to(source))
    selected.extend(Path('editor') / n for n in ('LICENSE', 'moby_classes.tsv', 'project_format.json'))
    selected.extend(Path('games') / n / 'game.json' for n in ('rac1', 'rac2', 'rac3', 'rac4'))
    selected.extend(Path(n) for n in ('COPYING', 'LICENSE.md', 'THIRD_PARTY_NOTICES.md'))
    audio = ('envelope', 'pitch', 'reverb', 'spu', 'sound_player')
    selected.extend(Path('port/audio') / (n + ext) for n in audio for ext in ('.h', '.cpp'))
    selected.extend(Path('port/assets/sound') / (n + ext) for n in ('adpcm', 'sound_bank', 'vag') for ext in ('.h', '.cpp'))
    selected.append(Path('port/assets/bytes.h'))
    inventory = {}
    for relative in sorted(set(selected)):
        path = source / relative
        raw = path.read_bytes()
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(raw)
        inventory[relative.as_posix()] = {'bytes': len(raw), 'sha256': hashlib.sha256(raw).hexdigest()}
    (destination / 'STANDALONE').write_text('Source-only Space Voyages asset extraction tools. No game content.\n', encoding='utf-8')
    metadata = {'schema': 1, 'project': 'OpenRAC', 'url': 'https://github.com/OpenRAC/OpenRAC',
                'snapshot': 'Space Voyages 0.8.4 / OpenRAC format-4 editor and matching audio API',
                'reason': 'Pinned readers preserve the established ship topology, authored lighting and native audio output.',
                'licenses': {'editor': 'MIT', 'port': 'GPL-3.0-or-later', 'tools/openrac_common': 'GPL-3.0-or-later'},
                'files': inventory}
    (destination / 'UPSTREAM.json').write_text(json.dumps(metadata, indent=2) + '\n', encoding='utf-8')
    print(f'Vendored {len(inventory)} source/metadata/license files; no game assets.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', required=True, type=Path)
    parser.add_argument('--out', type=Path, default=Path(__file__).parent / 'vendor/openrac')
    args = parser.parse_args()
    vendor(args.source.resolve(), args.out.resolve())
