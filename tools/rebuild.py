import pickle, struct, sys, pefile
d = pickle.load(open(sys.argv[1], 'rb')); out = sys.argv[2]
img = bytearray(d['img']); base = 0x400000; oep = d['oep']
byaddr = {v: k for k, v in d['apis'].items()}
size = len(img)
# group IAT runs
runs = []; cur = None
for off in range(0x1000, 0x12b000, 4):
    v = struct.unpack_from('<I', img, off)[0]
    if v in byaddr:
        dll = byaddr[v][0]
        if cur and cur['end'] == off and cur['dll'] == dll:
            cur['names'].append(byaddr[v][1]); cur['end'] = off + 4
        else:
            cur = {'dll': dll, 'start': off, 'end': off + 4, 'names': [byaddr[v][1]]}; runs.append(cur)
    elif v == 0 and cur and cur['end'] == off:
        cur = None
print('runs:', [(r['dll'], hex(r['start']), len(r['names'])) for r in runs])
# new import section
sec_rva = (size + 0xfff) & ~0xfff
buf = bytearray(); desc_size = 20 * (len(runs) + 1)
buf += b'\0' * desc_size
def add(b):
    global buf
    while len(buf) % 2: buf += b'\0'
    r = sec_rva + len(buf); buf += b; return r
descs = []
for r in runs:
    thunks = []
    for n in r['names']:
        if n.startswith('#'): thunks.append(0x80000000 | int(n[1:]))
        else: thunks.append(add(b'\0\0' + n.encode() + b'\0'))
    while len(buf) % 4: buf += b'\0'
    oft = sec_rva + len(buf); buf += b''.join(struct.pack('<I', t) for t in thunks) + b'\0' * 4
    for i, t in enumerate(thunks): struct.pack_into('<I', img, r['start'] + 4 * i, t)
    nm = add(r['dll'].encode() + b'\0')
    descs.append(struct.pack('<5I', oft, 0, 0, nm, r['start']))
buf[0:len(descs) * 20] = b''.join(descs)
sec_vsize = len(buf); sec_raw = (sec_vsize + 0xfff) & ~0xfff
buf += b'\0' * (sec_raw - len(buf))
# headers
pe = pefile.PE(data=bytes(img[:0x1000]) + b'\0' * 0, fast_load=True)
e_lfanew = struct.unpack_from('<I', img, 0x3c)[0]
fh = e_lfanew + 4; oh = fh + 20
nsec = struct.unpack_from('<H', img, fh + 2)[0]; ohsize = struct.unpack_from('<H', img, fh + 16)[0]
sh = oh + ohsize
# make raw == virtual for each section
for i in range(nsec):
    s = sh + 40 * i
    va = struct.unpack_from('<I', img, s + 12)[0]; vs = struct.unpack_from('<I', img, s + 8)[0]
    rs = (vs + 0xfff) & ~0xfff
    struct.pack_into('<I', img, s + 16, rs); struct.pack_into('<I', img, s + 20, va)
    struct.pack_into('<I', img, s + 36, 0xE0000060)  # code|idata|exec|read|write
# add section header
s = sh + 40 * nsec
assert s + 40 <= 0x400, 'no room for header'
img[s:s + 40] = struct.pack('<8sIIIIIIHHI', b'.newimp', sec_vsize, sec_rva, sec_raw, sec_rva, 0, 0, 0, 0, 0xC0000040)
struct.pack_into('<H', img, fh + 2, nsec + 1)
chars = struct.unpack_from('<H', img, fh + 18)[0] | 1; struct.pack_into('<H', img, fh + 18, chars)
struct.pack_into('<I', img, oh + 16, oep - base)          # entry
struct.pack_into('<I', img, oh + 32, 0x1000); struct.pack_into('<I', img, oh + 36, 0x1000)  # alignments
struct.pack_into('<I', img, oh + 56, sec_rva + sec_raw)   # SizeOfImage
struct.pack_into('<I', img, oh + 60, 0x1000)              # SizeOfHeaders
dd = oh + 96
struct.pack_into('<II', img, dd + 8 * 1, sec_rva, len(descs) * 20 + 20)
struct.pack_into('<II', img, dd + 8 * 5, 0, 0)
iat_lo = min(r['start'] for r in runs); iat_hi = max(r['end'] for r in runs)
struct.pack_into('<II', img, dd + 8 * 12, iat_lo, iat_hi - iat_lo)
img += b'\0' * (sec_rva - len(img))
open(out, 'wb').write(bytes(img) + bytes(buf))
p = pefile.PE(out)
print('entry', hex(p.OPTIONAL_HEADER.AddressOfEntryPoint + base))
for e in p.DIRECTORY_ENTRY_IMPORT: print(e.dll.decode(), len(e.imports), [i.name.decode() if i.name else i.ordinal for i in e.imports][:4])
