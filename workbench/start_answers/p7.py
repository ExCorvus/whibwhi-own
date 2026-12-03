from lib import *
e = exe()
def full(a, t, lim=120):
    f = e.function_of(a)
    print(f"== {t} {a:#x} {tuple(hex(x) for x in f) if f else None}")
    for l in compact(a, f[1] if f else a + 0x60, every=True, limit=lim):
        if not l.endswith("int3 "):
            print("  " + l)
full(0x2212190, "re-sort")
full(0x2212200, "case A")
full(0x2211c80, "user change cb", 40)
