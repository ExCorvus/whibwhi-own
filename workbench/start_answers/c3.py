from lib import *
e = exe()
print("== 0x2211310 every instruction")
for l in compact(0x2211310, 0x2211370, every=True):
    print("  " + l)
for fn in (0x539470, 0x2212200, 0x2212310, 0x22123e0, 0x5abc920, 0x1dbc550, 0x1c3a0f0, 0x5873bb0):
    f = e.function_of(fn)
    rb = [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 1)][:8]
    print(f"\n#### {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by {rb}")
    show("", fn, f[1] if f else fn + 0x80, limit=110)
