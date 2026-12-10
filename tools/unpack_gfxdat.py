"""Unpack Gearhead Garage .dat archives (Gfx24.dat, Gfx8.dat, ...): the game's "cLib!317" format.

Layout (from ghg.exe, functions around 0x47e320 / 0x47e5c0):
- text banner ending in NUL, then 16 bytes whose two halves XOR to "cLib!317";
  the first directory entry follows straight after.
- directory entries are 0x13c bytes, XORed with a 1024-byte keystream (built from a
  fixed string), then dwords 0..6 XORed with dwords 0x48..0x4e.
  dword0 flags (1 = block cipher, 2 = zlib), dword1 data offset, dword2 stored size,
  dword3 real size, dword4 next entry offset, name at byte 0x1c.
- data: if flags&1, each 8-byte block goes through the game's 64-bit block cipher
  (run here by emulating the game's own code), then the keystream XOR, then zlib if flags&2.
Usage: python3 -I unpack_gfxdat.py <ghg_unpacked.exe> <archive.dat> <out_dir>
"""
import os, struct, sys, zlib
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_EAX

exe, arc, out = sys.argv[1], sys.argv[2], sys.argv[3]
pe = pefile.PE(exe)
BASE = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()

def keystream(seed: bytes) -> bytes:
    k = bytearray(i & 0xff for i in range(0x400))
    n, j = len(seed), 0
    for rnd in range(7):
        for i in range(0x400):
            k[i] = (k[i] + rnd + 0x11) & 0xff
            back = seed[n - 1 - j]          # param_1[(param_1 - j) - 1 + n]
            k[i] = (seed[j] * k[i]) & 0xff
            j += 1
            t = (i + 0x13d) & 0x3ff
            k[t] = (k[t] + back + k[i]) & 0xff
            if j >= n:
                j = 0
    return bytes(k)

seed = img[0xf1708 - 0x1000 + 0x1000:].split(b'\0')[0]  # string at 0x4f1708
KS = keystream(seed)

# --- emulate the game's block cipher ---------------------------------------
mu = Uc(UC_ARCH_X86, UC_MODE_32)
size = (pe.OPTIONAL_HEADER.SizeOfImage + 0xfff) & ~0xfff
mu.mem_map(BASE, size); mu.mem_write(BASE, img[:size])
STK = 0x00200000; mu.mem_map(STK, 0x40000)
HEAP = 0x10000000; mu.mem_map(HEAP, 0x400000); heap = [HEAP]
STOP = 0x00300000; mu.mem_map(STOP, 0x1000)
NEW, FREE = 0x4ac835, 0x4a9030
def hook(uc, addr, sz, ud):
    sp = uc.reg_read(UC_X86_REG_ESP)
    ret = struct.unpack('<I', uc.mem_read(sp, 4))[0]
    if addr == NEW:
        n = struct.unpack('<I', uc.mem_read(sp + 4, 4))[0]
        a = heap[0]; heap[0] = (heap[0] + n + 15) & ~15
        uc.reg_write(UC_X86_REG_EAX, a)
    elif addr == FREE:
        pass
    uc.reg_write(UC_X86_REG_ESP, sp + 4); uc.reg_write(UC_X86_REG_EIP, ret)   # cdecl
mu.hook_add(UC_HOOK_CODE, hook, begin=NEW, end=NEW)
mu.hook_add(UC_HOOK_CODE, hook, begin=FREE, end=FREE)
def call(fn, this, *args):
    sp = STK + 0x3f000 - 4 * (len(args) + 1)
    mu.mem_write(sp, struct.pack('<I', STOP) + b''.join(struct.pack('<I', a) for a in args))
    mu.reg_write(UC_X86_REG_ESP, sp); mu.reg_write(UC_X86_REG_ECX, this)
    mu.emu_start(fn, STOP)
CIPHER = 0x512c70
call(0x47d410, CIPHER, 0)                       # construct cipher object, build tables
scratch = HEAP + 0x300000
call(0x47ec50, scratch, 0x4f1794, 0x28)         # derive key, key schedule
BUF = HEAP + 0x380000
def decrypt_blocks(data: bytes) -> bytes:
    n = len(data) & ~7
    mu.mem_write(BUF, data[:n])
    # run the block function in-place over the buffer with a small loop in Python
    for off in range(0, n, 8):
        call(0x47d7d0, CIPHER, BUF + off, BUF + off)
    return bytes(mu.mem_read(BUF, n)) + data[n:]

def xor_ks(b: bytes) -> bytes:
    return bytes(c ^ KS[i & 0x3ff] for i, c in enumerate(b))

data = open(arc, 'rb').read()
nul = data.index(b'\0')
h = data[nul + 1:nul + 17]
assert bytes(a ^ b for a, b in zip(h[:8], h[8:])) == b'cLib!317', 'not a cLib!317 archive'
pos = nul + 17
count = 0
stats = {'cipher': 0}
while pos < len(data):
    e = bytearray(xor_ks(data[pos:pos + 0x13c]))
    for i in range(7):
        v = struct.unpack_from('<I', e, 4 * i)[0] ^ struct.unpack_from('<I', e, 0x120 + 4 * i)[0]
        struct.pack_into('<I', e, 4 * i, v)
    flags, off, stored, real, nxt = struct.unpack_from('<5I', e)
    name = bytes(e[0x1c:0x120]).split(b'\0')[0].decode('latin1')
    blob = data[off:off + stored]
    if flags & 1:
        blob = decrypt_blocks(blob)
        stats['cipher'] += 1
    blob = xor_ks(blob)
    if flags & 2:
        blob = zlib.decompress(blob)
    assert len(blob) == real, (name, len(blob), real)
    if name.startswith('the lstream header'):   # root marker entry, not a file
        pos = nxt if nxt > pos else len(data)
        continue
    dst = os.path.join(out, *name.replace('\\', '/').split('/'))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    open(dst, 'wb').write(blob)
    count += 1
    if nxt <= pos:
        break
    pos = nxt
print(f'{count} files unpacked from {os.path.basename(arc)} ({stats["cipher"]} used the block cipher)')
