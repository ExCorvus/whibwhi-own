from lib import *
e = exe()
print("== 0x6aece0 every instruction")
for l in compact(0x6aece0, 0x6aef31, every=True):
    print("  " + l)
for fn in (0x2211310, 0x6aeb00, 0x6aef40, 0x2212160, 0x2212190):
    f = e.function_of(fn)
    rb = [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 1)][:10]
    print(f"\n#### {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by {rb}")
    show("", fn, f[1] if f else fn + 0x80, limit=120)
