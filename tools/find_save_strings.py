import re, sys
d = open(r'G:\Games\Ratatouille\Rat\overlay.exe', 'rb').read()
base = 0x400000
for m in re.finditer(rb'[ -~]{4,}', d):
    s = m.group()
    l = s.lower()
    if ((b'profil' in l) or (b'corrupt' in l) or (b'creat' in l and b'fail' in l)
            or (b'fail' in l and b'sav' in l)
            or (b'save' in l and (b'error' in l or b'fail' in l or b'invalid' in l or b'cannot' in l))):
        print(hex(base + m.start()), s[:120])
