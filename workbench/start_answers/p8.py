from lib import *
import struct
e = exe(); base = e.image_base; d = e.data
for a in (0x5389d0, 0x22347a0, 0x2234970, 0x4fd1ab0, 0x22347d0, 0x2257700):
    rr = [(hex(s), hex(f)) for s, f, i in e.rip_references(a)][:5]
    n = d.count(struct.pack("<Q", base + a))
    print(hex(a), "rip-refs", rr, "data pointers", n)
for a in (0x22347d0, 0x2257700, 0x11f740, 0x4fd1ad0):
    f = e.function_of(a)
    print("==", hex(a), tuple(hex(x) for x in f))
    lines = [l for l in compact(f[0], f[1], limit=200) if ("call" in l or "'" in l)]
    for l in lines[:22]:
        print("  " + l)
