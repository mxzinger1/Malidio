#!/usr/bin/env python3
"""Build the versioned package accepted by Ludashi Components."""
import argparse
import hashlib
import json
import re
import zipfile
from pathlib import Path


def package(library, version, commit, output):
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{0,63}', version):
        raise ValueError('version must use letters, numbers, dots, underscores, or hyphens')
    data = library.read_bytes()
    if data[:5] != b'\x7fELF\x02' or data[18:20] != b'\xb7\x00':
        raise ValueError('expected an ARM64 ELF library')
    metadata = dict(schemaVersion=1, type='gladio', name='Gladio',
                    packageVersion=version, driverVersion=version,
                    libraryName='libGL.so.1', sha256=hashlib.sha256(data).hexdigest(),
                    sourceCommit=commit,
                    description=f'Gladio Direct {version} for Android ARM64')
    output.mkdir(parents=True, exist_ok=True)
    path = output / f'Malidio {version}.zip'
    with zipfile.ZipFile(path, 'w', compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr('meta.json', json.dumps(metadata, indent=2) + '\n')
        archive.writestr('libGL.so.1', data)
    return path


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--commit', required=True)
    parser.add_argument('--output', type=Path, default=Path('dist'))
    args = parser.parse_args()
    print(package(args.library, args.version, args.commit, args.output))
