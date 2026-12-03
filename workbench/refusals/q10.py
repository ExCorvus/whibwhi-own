import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
name, va, size = exe.sections[0][0], exe.sections[0][1], exe.sections[0][2]
data = bytes(exe.read(va, size))
hits = []
for m in re.finditer(rb"\xBA\x04\x00\x00\x00", data):
    s = m.start()
    win = data[s:s+24]
    c = re.search(rb"(?:\x41)?\xFF[\x50-\x57]\x78", win)
    if c:
        hits.append((va + s, va + s + c.start()))
print(len(hits), "places where 'mov edx, 4' is followed within 24 bytes by a call through +0x78")
for a, c in hits[:40]:
    f = exe.function_of(c)
    print(hex(a), "call at", hex(c), "fn", hex(f[0]) if f else None)
