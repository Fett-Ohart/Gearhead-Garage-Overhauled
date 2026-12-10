import sys, struct, pefile
from unicorn import *
from unicorn.x86_const import *
src, dst = sys.argv[1], sys.argv[2]
pe = pefile.PE(src)
base = pe.OPTIONAL_HEADER.ImageBase; size = pe.OPTIONAL_HEADER.SizeOfImage
mu = Uc(UC_ARCH_X86, UC_MODE_32)
mu.mem_map(base, (size + 0xfff) & ~0xfff)
mu.mem_write(base, pe.get_memory_mapped_image()[:size])
STK = 0x00100000; mu.mem_map(STK, 0x100000); esp = STK + 0xff000
API = 0x70000000; mu.mem_map(API, 0x100000)
HEAP = 0x10000000; mu.mem_map(HEAP, 0x4000000); heap = [HEAP]
TEB = 0x7ffd0000; mu.mem_map(TEB, 0x2000)
apis = {}; byaddr = {}; mods = {}; calls = []
def stub(dll, name):
    k = (dll.lower(), name)
    if k not in apis:
        a = API + 0x10 * (len(apis) + 1); apis[k] = a; byaddr[a] = k
        mu.mem_write(a, b'\xc3')
    return apis[k]
def modh(n):
    n = n.lower()
    if not n.endswith('.dll'): n += '.dll'
    if n not in mods: mods[n] = 0x60000000 + 0x100000 * (len(mods) + 1)
    return mods[n]
def cstr(a):
    b = mu.mem_read(a, 256); return bytes(b.split(b'\0')[0]).decode('latin1')
for e in pe.DIRECTORY_ENTRY_IMPORT:
    for i in e.imports:
        mu.mem_write(i.address, struct.pack('<I', stub(e.dll.decode(), i.name.decode() if i.name else '#%d' % i.ordinal)))
hmod = {v: k for k, v in mods.items()}
def arg(n):
    sp = mu.reg_read(UC_X86_REG_ESP); return struct.unpack('<I', mu.mem_read(sp + 4 + 4 * n, 4))[0]
def ret(val, nargs):
    sp = mu.reg_read(UC_X86_REG_ESP); ra = struct.unpack('<I', mu.mem_read(sp, 4))[0]
    mu.reg_write(UC_X86_REG_EAX, val & 0xffffffff); mu.reg_write(UC_X86_REG_ESP, sp + 4 + 4 * nargs); mu.reg_write(UC_X86_REG_EIP, ra)
state = {'oep': None}
def on_api(uc, addr, sz, ud):
    dll, name = byaddr.get(addr, (None, None))
    if name == 'GetModuleHandleA':
        p = arg(0); ret(base if p == 0 else modh(cstr(p)), 1)
    elif name == 'LoadLibraryA':
        ret(modh(cstr(arg(0))), 1)
    elif name == 'GetProcAddress':
        h, p = arg(0), arg(1)
        dn = {v: k for k, v in mods.items()}.get(h, 'kernel32.dll' if h == base else '?%x' % h)
        nm = ('#%d' % p) if p < 0x10000 else cstr(p)
        a = stub(dn, nm); calls.append((dn, nm, a)); ret(a, 2)
    elif name == 'VirtualAlloc':
        s = (arg(1) + 0xfff) & ~0xfff; a = heap[0]; heap[0] += s; ret(a, 4)
    elif name == 'VirtualFree':
        ret(1, 3)
    elif name == 'VirtualProtect':
        old = arg(3)
        if old: mu.mem_write(old, struct.pack('<I', 4))
        ret(1, 4)
    else:
        print('unhandled API', dll, name, 'from', hex(struct.unpack('<I', mu.mem_read(mu.reg_read(UC_X86_REG_ESP), 4))[0])); uc.emu_stop()
mu.hook_add(UC_HOOK_CODE, on_api, begin=API, end=API + 0xfffff)
text = pe.sections[0]; tlo = base + text.VirtualAddress; thi = tlo + text.Misc_VirtualSize
def on_text(uc, addr, sz, ud):
    if bytes(uc.mem_read(addr,1)) == b'\xc3' and len(calls) < 5: return
    state['oep'] = addr; uc.emu_stop()
mu.hook_add(UC_HOOK_CODE, on_text, begin=tlo, end=thi - 1)
def on_bad(uc, access, addr, sz, val, ud):
    print('bad mem', access, hex(addr), 'eip', hex(uc.reg_read(UC_X86_REG_EIP))); return False
mu.hook_add(UC_HOOK_MEM_INVALID, on_bad)
mu.reg_write(UC_X86_REG_ESP, esp)
mu.mem_write(esp, struct.pack('<I', API))  # return address for entry
ep = base + pe.OPTIONAL_HEADER.AddressOfEntryPoint
try:
    mu.emu_start(ep, 0xffffffff, count=500_000_000)
except UcError as e:
    print('emu error', e, hex(mu.reg_read(UC_X86_REG_EIP)))
print('OEP', hex(state['oep']) if state['oep'] else None, 'apis resolved', len(calls))
if not state['oep']: sys.exit(1)
img = bytearray(mu.mem_read(base, size))
import pickle
pickle.dump({'img': bytes(img), 'oep': state['oep'], 'calls': calls, 'apis': apis}, open(dst, 'wb'))
