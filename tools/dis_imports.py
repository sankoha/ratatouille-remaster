import sys, struct, pefile
from capstone import *

EXE = r'G:\Games\Ratatouille\Rat\overlay.exe'
BASE = 0x400000
d = open(EXE, 'rb').read()
pe = pefile.PE(EXE, fast_load=True)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
imp = {}
for e in pe.DIRECTORY_ENTRY_IMPORT:
    for i in e.imports:
        imp[i.address] = e.dll.decode() + '!' + (i.name.decode() if i.name else '#' + str(i.ordinal))
md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = True

def dis(start, nbytes):
    off = start - BASE
    for ins in md.disasm(d[off:off + nbytes], start):
        note = ''
        for a, nm in imp.items():
            if hex(a) in ins.op_str:
                note += '   ; ' + nm
        # immediate refs into .rdata strings
        for op in ins.operands:
            if op.type == 2 and 0x600000 <= op.imm < 0x800000:
                o = op.imm - BASE
                if 0 <= o < len(d) and 32 <= d[o] < 127:
                    e = d.find(b'\0', o, o + 90)
                    s = d[o:e]
                    if len(s) >= 3 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
                        note += '   ; "%s"' % s.decode('ascii', 'replace')
        print('%08x: %-38s%s' % (ins.address, ins.mnemonic + ' ' + ins.op_str, note))
        if ins.mnemonic == 'int3':
            pass

if __name__ == '__main__':
    start = int(sys.argv[1], 16)
    n = int(sys.argv[2], 16)
    dis(start, n)
