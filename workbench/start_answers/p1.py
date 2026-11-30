from lib import *
e = exe()
def full(a, b, t):
    print(f"== {t} {a:#x}")
    for l in compact(a, b, every=True):
        if not l.endswith("int3 "):
            print("  " + l)
full(0x59257e0, 0x5925875, "register")
for fn in (0x5925880, 0x5925920, 0x59259e0):
    f = e.function_of(fn)
    full(fn, f[1] if f else fn + 0x40, f"fn {f}")
for t in (0x59257e0, 0x539470, 0x6aeb00, 0x2212190):
    print(hex(t), "callers", [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(t, 2)][:8])
    print("   addr taken:", [(hex(s), hex(f), i.mnemonic + " " + i.op_str) for s, f, i in e.rip_references(t)][:6])
