"""Disassemble a byte range of the game exe: python dis_range.py <rva_hex> <length_hex> [...]"""
import sys
from capstone import *

EXE = r'G:\Games\Ratatouille\Rat\overlay.exe'
d = open(EXE, 'rb').read()
md = Cs(CS_ARCH_X86, CS_MODE_32)
md.skipdata = True

args = sys.argv[1:]
for i in range(0, len(args), 2):
    start = int(args[i], 16)
    n = int(args[i + 1], 16)
    print(f'--- rva {start:#x} .. {start + n:#x}')
    for ins in md.disasm(d[start:start + n], 0x400000 + start):
        print(f'  {ins.address:08x}: {ins.bytes.hex(" "):26s} {ins.mnemonic} {ins.op_str}')
