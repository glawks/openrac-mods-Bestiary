#!/usr/bin/env python3
"""Build the Windows unpacked preparer, including its offline native audio helper.

Run with the versions in requirements-assets-build.txt. Only source and
third-party runtimes enter the folder. Native executables/libraries stay separate
and inspectable; no UPX or self-extracting native payload. No game installation is read.
"""
from __future__ import annotations

import argparse
import hashlib
import importlib.metadata
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent


def run(command):
    subprocess.run([str(x) for x in command], check=True)


def freeze(out, work, cmake, baker=None):
    if os.name != 'nt':
        raise ValueError('Build this Windows executable on Windows')
    if out.exists():
        raise ValueError('Choose a new release output directory')
    work.mkdir(parents=True, exist_ok=True)
    if baker is None:
        audio_build = work / 'audio'
        run([cmake, '-S', HERE / 'audio_bake', '-B', audio_build, '-A', 'x64'])
        run([cmake, '--build', audio_build, '--config', 'Release', '--parallel', '4'])
        baker = audio_build / 'Release/space_native_audio_bake.exe'
    if not baker.is_file():
        raise ValueError('Native audio helper is missing')
    # Copy the audited source allowlist only, never a developer's adjacent files,
    # generated exports, Python caches or private local data into the release.
    vendor_source = HERE / 'vendor/openrac'
    vendor_bundle = Path(tempfile.mkdtemp(prefix='source-bundle-', dir=work)) / 'vendor/openrac'
    metadata = json.loads((vendor_source / 'UPSTREAM.json').read_text(encoding='utf-8'))
    for relative in (*metadata['files'], 'UPSTREAM.json', 'STANDALONE'):
        source = vendor_source / relative
        if relative in metadata['files']:
            expected = metadata['files'][relative]
            raw = source.read_bytes()
            if len(raw) != expected['bytes'] or hashlib.sha256(raw).hexdigest() != expected['sha256']:
                raise ValueError('Vendored source changed before freezing: ' + relative)
        target = vendor_bundle / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
    # Vendor modules stay real files under vendor/openrac. Their own paths locate
    # source metadata at runtime. Excluding them from PYZ prevents shadow copies
    # whose __file__ would incorrectly point outside that layout.
    names = {p.stem for p in (HERE / 'vendor/openrac/editor').glob('*.py')}
    names.update(('openrac_common', 'enhanced'))
    # Pillow's optional scientific/image GUI integrations are unnecessary here.
    names.update(('numpy', 'scipy', 'matplotlib', 'tkinter', 'IPython', 'pytest'))
    bundle_dist = Path(tempfile.mkdtemp(prefix='onedir-dist-', dir=work))
    command = [sys.executable, '-m', 'PyInstaller', '--onedir', '--contents-directory', '_internal', '--console', '--noupx',
               '--clean', '--name', 'space-voyages-assets', '--distpath', bundle_dist,
               '--workpath', work / 'pyinstaller', '--specpath', work,
               '--paths', HERE, '--add-data', str(vendor_bundle.parent) + os.pathsep + 'vendor',
               '--add-binary', str(baker) + os.pathsep + '.',
               '--hidden-import', 'verify_assets']
    for name in sorted(names):
        command.extend(('--exclude-module', name))
    command.append(HERE / 'prepare_assets.py')
    run(command)
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(bundle_dist / 'space-voyages-assets', out)
    licenses = out / 'LICENSES'
    licenses.mkdir()
    shutil.copyfile(HERE / 'vendor/openrac/COPYING', licenses / 'OpenRAC-GPL-3.0.txt')
    shutil.copyfile(HERE / 'vendor/openrac/editor/LICENSE', licenses / 'OpenRAC-editor-MIT.txt')
    python_license = Path(sys.base_prefix) / 'LICENSE.txt'
    if not python_license.is_file():
        python_license = Path(sys.base_prefix) / 'LICENSE'
    if python_license.is_file():
        shutil.copyfile(python_license, licenses / 'Python.txt')
    versions = {}
    for package in ('Pillow', 'PyInstaller', 'pyinstaller-hooks-contrib', 'altgraph', 'packaging', 'pefile', 'pywin32-ctypes'):
        distribution = importlib.metadata.distribution(package)
        versions[package] = distribution.version
        for relative in distribution.files or ():
            if any(word in relative.name.lower() for word in ('license', 'copying')) and distribution.locate_file(relative).is_file():
                target = licenses / (package + '-' + relative.name)
                shutil.copyfile(distribution.locate_file(relative), target)
    inventory = {path.relative_to(out).as_posix(): {'bytes': path.stat().st_size, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
                 for path in sorted(out.rglob('*')) if path.is_file()}
    (out / 'build-info.json').write_text(json.dumps({'schema': 2, 'python': sys.version, 'packages': versions,
             'distribution': {'mode': 'onedir', 'contents_directory': '_internal', 'upx': False}, 'files': inventory,
             'content': 'Code, source readers, Pillow/Python and native audio renderer only; zero game resources. Native code is distributed as separate files.'}, indent=2) + '\n', encoding='utf-8')
    print('Built unpacked preparer directory: ' + str(out))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--work', required=True, type=Path)
    parser.add_argument('--cmake', default=shutil.which('cmake'))
    parser.add_argument('--audio-baker', type=Path)
    args = parser.parse_args()
    if not args.cmake and not args.audio_baker:
        parser.error('CMake is required, or provide --audio-baker')
    freeze(args.out.resolve(), args.work.resolve(), args.cmake, args.audio_baker.resolve() if args.audio_baker else None)
