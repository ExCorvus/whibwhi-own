import sys, struct, uuid
import numpy as np
exec(open("w1.py").read().split("# RTTI")[0])
d = w.data
def guid_rvas(g):
    b = uuid.UUID(g).bytes_le
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out
va, b = w._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16) | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
def raw_refs(target):
    hits = set()
    for extra in (0, 1, 2, 4):
        for h in np.nonzero(pos + 4 + extra + disp == target)[0].tolist():
            hits.add(va + h)
    return sorted(hits)
for n, (prov, iid) in pairs.items():
    for kind, g in (("prov", prov), ("iid", iid)):
        for r in guid_rvas(g):
            for off in (0, 8):
                hs = raw_refs(r + off)
                fns = sorted(set(hex(w.function_of(h)[0]) if w.function_of(h) else "nopdata@" + hex(h) for h in hs))
                if hs:
                    print(f"pair {n:2} {kind} {r:#x}+{off}: {len(hs)} sites, functions {fns[:6]}")
