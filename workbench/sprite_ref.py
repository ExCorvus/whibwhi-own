import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
off = 0x678094b
for name, va, vs, raw, rs in exe.sections:
    if raw <= off < raw + rs:
        rva = va + off - raw
        # back to string start
        while exe.read(rva - 1, 1)[0] >= 0x20 and exe.read(rva - 1, 1)[0] < 0x7f: rva -= 1
        print(name, hex(rva), exe.cstring(rva))
        refs = exe.rip_references(rva)
        print("refs", len(refs))
        for site, fn, ins in refs[:10]:
            r = exe.function_of(site)
            print(" ", hex(site), "fn", hex(r[0]) if r else None, (r[1]-r[0]) if r else None, ins.mnemonic)
        # also absolute pointers to it in data
        import struct
        p = struct.pack("<Q", 0x140000000 + rva)
        d = exe.data; i = d.find(p); n = 0
        while i >= 0 and n < 6:
            print("  pointer at file", hex(i)); n += 1; i = d.find(p, i + 1)
