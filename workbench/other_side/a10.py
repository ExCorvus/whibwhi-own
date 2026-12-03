from oslib import *
e = exe()
for a in (0xb59e40, 0xcc44b0, 0x1d83480, 0x1ee1200, 0x22185a0, 0x248e070, 0x32b5e50, 0x374f2d0, 0x50070f0, 0x5a9b5b0):
    r = dump(a)
    b, en, lines, calls = r
    seq = []
    for s, m, t in calls:
        if isinstance(t, str):
            seq.append("i" + t.replace("qword ptr ", ""))
        else:
            seq.append(("OPEN" if t == 0xb5b6b0 else "CLOSE" if t == 0xb5b6f0 else f"{t:#x}"))
    print("   ", " ".join(seq)[:420])
    for s in [l for l in lines if '"' in l or "IMPORT" in l][:6]:
        print("     ", s.strip()[:140])
    rb = e.reached_by(b, 1)
    print("    callers:", sorted(set(hex(y) if y else "piece" for x, y, z in rb))[:8], "ptrs:", [f"{r_:#x}" for n, r_ in ptr_refs([b])[b]][:4])
