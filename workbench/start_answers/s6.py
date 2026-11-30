from lib import *
e = exe()
for fn in (0x2218410, 0x22185a0):
    f = e.function_of(fn)
    print(f"\n#### {fn:#x} {tuple(hex(x) for x in f)} reached by",
          [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 1)][:10])
    show("", fn, f[1], limit=200)
print("\n#### pieces 0x2218700..0x22188a0")
for l in compact(0x2218700, 0x22188a0, every=True):
    if not l.endswith("int3 "):
        print("  " + l)
for p in (0x2218710, 0x2218720, 0x2218870, 0x2218880, 0x2218890):
    r = e.rip_references(p)
    print(f"  piece {p:#x} reached by calls:", [(hex(a), hex(b) if b else None) for a, b, c in e.reached_by(p, 1)][:6],
          "addr taken:", [(hex(s), hex(f)) for s, f, i in r][:6])
