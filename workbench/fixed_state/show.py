import pickle, sys
blocks = pickle.load(open("blocks.pkl", "rb"))
def show(sz, lo, hi):
    for off in range(lo, hi, 4):
        v = blocks[sz].get(off)
        if v is None: continue
        t = " ".join(f"{a}" + (f"({c})" if c >= 0 else "(all)") for a, c in v[:7])
        print(f"  {sz} +{off:#05x}: {t}")
for sz in (380, 396, 404, 420):
    show(sz, 0x80, 0x9c); show(sz, 0x170, sz)
    print()
