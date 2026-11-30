import sys, struct, uuid
exec(open("w5.py").read().split("\nfor n, (prov")[0])
T = 0x3108a0
names_by_slot = {}
for n, (prov, iid) in pairs.items():
    pass
skip = ("error.cpp", "GameRuntimeServiceEntry.h", "asyncapi.cpp", "wil\\", "resultmacros")
for e_i in range(0, 22):
    entry = T + 8 * 7 * e_i
    vals = [q(entry + 8 * k) for k in range(7)]
    desc = []
    allstr = set()
    for k, v in enumerate(vals):
        r = v - base if v > base else v
        if 0x1000 <= r < 0x30f000:
            s = {x for x in strs(r, depth=2) if not any(t in x for t in skip)}
            allstr |= s
            desc.append(hex(r))
        elif 0x310000 <= r < 0x435000:
            try:
                desc.append("rdata:" + w.cstring(r)[:40])
            except Exception:
                desc.append("rdata:" + hex(r))
        else:
            desc.append(hex(v))
    print(f"entry {e_i:2} @ {entry:#x}: {desc}")
    for s in sorted(allstr)[:6]:
        print("      ", s)

