from lib import *
e = exe()
def full(a, t, lim=80):
    f = e.function_of(a)
    print(f"== {t} {a:#x} {tuple(hex(x) for x in f) if f else None}")
    for l in compact(a, f[1] if f else a + 0x60, every=True, limit=lim):
        if not l.endswith("int3 "):
            print("  " + l)
full(0x2219490, "add result callback")
full(0x5abc920, "keep user")
full(0x5389e0, "calls table update", 40)
def chain(a, depth=6):
    cur = [a]
    for d in range(depth):
        nxt = []
        for c in cur:
            r = e.reached_by(c, 1)
            fs = sorted({(b or p) for s, b, p in r if (b or p)})
            print(f"  level {d+1}: {c:#x} <- {[hex(x) for x in fs][:6]}")
            nxt += fs[:3]
        cur = nxt[:4]
        if not cur:
            break
print("chain above 0x5389e0"); chain(0x5389e0)
print("chain above 0x5bb5390"); chain(0x5bb5390, 4)
print("chain above 0x85e860"); chain(0x85e860, 3)
full(0x85e860, "sets +0x661", 90)
