"""Probe a supplied APK for engine/ABI and packaging. No guest code execution."""
import sys, zipfile, pathlib, re, struct, subprocess, tempfile
with zipfile.ZipFile(sys.argv[1]) as z, tempfile.TemporaryDirectory() as tmp:
    names = z.namelist()
    libs = [n for n in names if re.fullmatch(r'lib/[\w-]+/[\w.+-]+\.so', n)]
    abis = sorted({n.split('/')[1] for n in libs})
    print('ABIs:', ', '.join(abis) or 'none')
    print('Embedded split APKs:', ', '.join(n for n in names if n.endswith('.apk')) or 'none')
    print('Unity resources:', ', '.join(n for n in names if n.endswith(('globalgamemanagers', 'global-metadata.dat','unity default resources','boot.config'))) or 'none')
    print('Managed assemblies:',sum(n.endswith('.dll') for n in names))
    for n in libs:
        if n.split('/')[1] != ('arm64-v8a' if 'arm64-v8a' in abis else abis[0]): continue
        b=z.read(n); path=pathlib.Path(tmp,'lib.so');path.write_bytes(b)
        if b[:4]!=b'\x7fELF': raise ValueError(n)
        out=subprocess.check_output(['readelf','-dW',path],text=True)
        print(n, 'ELF machine',struct.unpack_from('<H',b,18)[0], 'needs', ', '.join(re.findall(r'\(NEEDED\).*?\[(.*?)\]',out)))
        if n.endswith('/libunity.so'):
            print('Unity version candidates:', ', '.join(sorted(set(m.decode() for m in re.findall(rb'\b(?:20[12]\d|6000)\.\d+\.\d+[fp]\d+\b', b)))[:12]))
