from lib import *
e = exe()
print("== 0x539470 every instruction 0x539470..0x5395f0")
for l in compact(0x539470, 0x5395f0, every=True):
    print("  " + l)
for fn in (0x2211510, 0x580bb30, 0x5ea6780, 0x58f96e0, 0x299090):
    f = e.function_of(fn)
    rb = [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 0)][:8]
    print(f"\n#### {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by {rb}")
    for l in compact(fn, f[1] if f else fn + 0x60, limit=90, every=True):
        print("  " + l)
