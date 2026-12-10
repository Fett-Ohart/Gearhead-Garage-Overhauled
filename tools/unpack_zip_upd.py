"""Unpack the zip-type official updates (Patch3, Santa, PatchD3D).

Layout seen in these files: a tagged header (title, description, install folder),
then a small embedded Windows program (the update's helper), then a normal zip
holding the files. Usage: python3 -I unpack_zip_upd.py <file.upd> <out_dir>
"""
import io, json, os, re, sys, zipfile

src, out = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
mz = data.find(b'MZ')
# the real zip is the last local-file header that opens as a zip
zip_at = None
for m in re.finditer(rb'PK\x03\x04', data):
    nlen = int.from_bytes(data[m.start() + 26:m.start() + 28], 'little')
    name = data[m.start() + 30:m.start() + 30 + nlen]
    if 0 < nlen < 260 and re.fullmatch(rb'[\x20-\x7e]+', name):
        zip_at = m.start()
        break
if zip_at is None:
    sys.exit('no zip payload found: this update uses the custom format (part 0.3)')
texts = [t.decode('latin1') for t in re.findall(rb'[\x20-\x7e]{6,}', data[:mz])]
os.makedirs(out, exist_ok=True)
open(os.path.join(out, 'helper.exe.bin'), 'wb').write(data[mz:zip_at])
with zipfile.ZipFile(io.BytesIO(data[zip_at:])) as z:
    z.extractall(os.path.join(out, 'files'))
    names = z.namelist()
info = {'source': os.path.basename(src), 'header_texts': texts,
        'helper_bytes': zip_at - mz, 'zip_offset': zip_at, 'files': names}
json.dump(info, open(os.path.join(out, 'info.json'), 'w'), indent=2)
print(json.dumps(info, indent=2))
