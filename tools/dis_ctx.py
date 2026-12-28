import struct, sys
from capstone import *

EXE = r'G:\Games\Ratatouille\Rat\overlay.exe'
d = open(EXE, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
opt = pe + 24
so = opt + struct.unpack_from('<H', d, pe + 20)[0]
secs = []
for i in range(nsec):
    name = d[so + i*40:so + i*40 + 8].rstrip(b'\0').decode()
    vs, va, rs, ro = struct.unpack_from('<IIII', d, so + i*40 + 8)
    secs.append((name, va, vs, ro, rs))
def off(rva):
    for n, va, vs, ro, rs in secs:
        if va <= rva < va + max(vs, rs):
            return ro + (rva - va)
def dis(rva, n, label=''):
    print(f'--- {label} rva {rva:#x} (va {0x400000+rva:#x})')
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.skipdata = True
    for ins in md.disasm(d[rva:rva+n], 0x400000 + rva):
        print(f'  {ins.address:08x}: {ins.bytes.hex(" "):24s} {ins.mnemonic} {ins.op_str}')

imp_rva = struct.unpack_from('<I', d, opt + 96 + 8)[0]
o = off(imp_rva)
i = 0
print('== DINPUT8 / XINPUT imports')
while True:
    ilt, ts, fc, name_rva, iat = struct.unpack_from('<IIIII', d, o + i*20)
    if name_rva == 0: break
    no = off(name_rva)
    nm = d[no:d.index(b'\0', no)].decode()
    if nm.upper().startswith(('DINPUT', 'XINPUT')):
        print(f'{nm} IAT {0x400000+iat:#x}')
        t = off(ilt); k = 0
        while True:
            v = struct.unpack_from('<I', d, t + k*4)[0]
            if v == 0: break
            if not (v & 0x80000000):
                fo = off(v); fn = d[fo+2:d.index(b'\0', fo+2)].decode()
                print(f'   [{k}] {0x400000+iat+k*4:#x} {fn}')
            k += 1
    i += 1

cmd = sys.argv[1] if len(sys.argv) > 1 else 'all'
if cmd == 'winkey':
    dis(0x2A9190, 0x70, 'winkey ctx')
if cmd == 'ctx':
    for a in sys.argv[2:]:
        dis(int(a, 16), 0x40, 'ctx')
