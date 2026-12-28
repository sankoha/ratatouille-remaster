import os, struct, glob
v = r'G:\Games\Ratatouille\Rat\VIDEOS\NTSC'
fin = r'G:\Games\Ratatouille\_cutscenes'
tot = have = 0; bad = []
for p in sorted(glob.glob(os.path.join(v, '*.BIK'))):
    name = os.path.basename(p)[:-4]
    b = open(p, 'rb').read(32); fr = struct.unpack_from('<I', b, 8)[0]
    d = os.path.join(fin, name)
    n = len(glob.glob(os.path.join(d, 'f*.jpg'))) if os.path.isdir(d) else 0
    tot += fr; have += n
    flag = '' if n == fr else '  <-- MISMATCH'
    print(f'{name:10s} BIK {fr:5d}  jpg {n:5d}{flag}')
    if n != fr: bad.append((name, fr, n))
print('TOTAL BIK', tot, 'on disk', have, 'mismatches', bad)
