"""Inspect the release ZIP without executing or extracting the game."""
import hashlib
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as apk:
    for name in ('libcocos2dcpp.so', 'libfmod.so'):
        with apk.open('lib/arm64-v8a/' + name) as so:
            header = so.read(64)
            if (header[:6] != b'\x7fELF\x02\x01' or
                    struct.unpack_from('<HH', header, 16) != (3, 183)):
                sys.exit(f'{name}: not an AArch64 shared object')
            print(name, 'AArch64 ELF', hashlib.sha256(header + so.read()).hexdigest())
    assets = [f for f in apk.infolist() if f.filename.startswith('assets/') and f.file_size]
    if not assets:
        sys.exit('Missing game assets')
    print(len(assets), 'nonempty asset files')
