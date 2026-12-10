"""Unpack installer-type official updates (Patch1, WinXP; Patch2 is detected but deferred).

These .upd files carry a tagged header and then a full Windows installer whose
payload is a resource of type RAW. Patch1 and WinXP hold a plain zip there.
Patch2 (Service Pack 1) holds a second installer with a custom-compressed
overlay; decoding it is deferred (Fett, 2026-12-10).
Usage: python3 -I unpack_installer_upd.py <file.upd> <out_dir>
"""
import io, json, os, re, sys, zipfile
import pefile

src, out = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
mz = data.find(b'MZ')
texts = [t.decode('latin1') for t in re.findall(rb'[\x20-\x7e]{6,}', data[:mz])]
pe = pefile.PE(data=data[mz:])
os.makedirs(out, exist_ok=True)
info = {'source': os.path.basename(src), 'header_texts': texts, 'resources': []}
for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
    tname = str(t.name) if t.name else str(t.struct.Id)
    for e in t.directory.entries:
        ename = str(e.name) if e.name else str(e.struct.Id)
        for l in e.directory.entries:
            blob = pe.get_data(l.data.struct.OffsetToData, l.data.struct.Size)
            entry = {'type': tname, 'id': ename, 'size': len(blob)}
            if blob[:4] == b'PK\x03\x04':
                with zipfile.ZipFile(io.BytesIO(blob)) as z:
                    z.extractall(os.path.join(out, 'files'))
                    entry['kind'] = 'zip'
                    entry['files'] = z.namelist()
            elif blob[:2] == b'MZ':
                open(os.path.join(out, 'inner_installer.exe.bin'), 'wb').write(blob)
                entry['kind'] = 'nested installer (custom compression, decoding deferred)'
            info['resources'].append(entry)
json.dump(info, open(os.path.join(out, 'info.json'), 'w'), indent=2)
print(json.dumps(info, indent=2))
