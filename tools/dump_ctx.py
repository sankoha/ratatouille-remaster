import sys
d = open(sys.argv[1], "rb").read()
def hd(rva, n, label):
    print(f"{label:18s} {rva:#08x}: {d[rva:rva+n].hex(' ')}")
hd(0x1C6908, 56, "fpsfix area")
hd(0x255008, 24, "disc bypass 3")
hd(0x254D84, 24, "dir overwrite")
hd(0x254FD0, 16, "disc 2 start")
hd(0x27A9E8, 24, "borderless ctx")
hd(0x274744, 24, "windowed ctx")
hd(0x258D00, 24, "window pos ctx")
hd(0x257E50, 32, "customres ctx")
hd(0x270985, 32, "cursor hook ctx")
hd(0x20BA38, 16, "fps draw ctx")
