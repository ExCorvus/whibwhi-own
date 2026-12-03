from oslib import *
import numpy as np
e = exe()
for a in (0x28c9680, 0x28c9730, 0x28c97c0, 0x51d2460, 0xe8960, 0x28c9910, 0x4f65820, 0x50143f0, 0x4f8ec10, 0x28c9950, 0x55b23e0, 0x28c68e0, 0x28c9450, 0x28c9430, 0x550db40):
    r = dump(a)
    if r:
        b, en, lines, calls = r
        print("   calls:", ", ".join((f"{m} {t:#x}" if not isinstance(t, str) else f"icall {t}") + f"@{s:#x}" for s, m, t in calls)[:600])
# indirect calls through vtable displacements 0x210..0x280
va, b = e._code()
res = {}
for disp in range(0x210, 0x288, 8):
    pat = struct.pack("<I", disp)
    hits = []
    arr = b
    m = (arr[:-6] == 0xFF) & ((arr[1:-5] & 0xF8) == 0x90) & (arr[2:-4] == pat[0]) & (arr[3:-3] == pat[1]) & (arr[4:-2] == 0) & (arr[5:-1] == 0)
    m2 = (arr[:-6] == 0xFF) & ((arr[1:-5] & 0xF8) == 0xA0) & (arr[2:-4] == pat[0]) & (arr[3:-3] == pat[1]) & (arr[4:-2] == 0) & (arr[5:-1] == 0)
    for h in np.nonzero(m | m2)[0].tolist():
        hits.append(va + h)
    res[disp] = hits
with open(OUT + r"\vt_callsites.txt", "w") as fh:
    for disp, hits in res.items():
        fh.write(f"disp {disp:#x}: {len(hits)} sites\n")
        for h in hits:
            f = e.function_of(h)
            fh.write(f"  {h:#x} in fn {f[0]:#x}\n" if f else f"  {h:#x} (no fn)\n")
        print(f"disp {disp:#x}: {len(hits)} sites", [hex(h) for h in hits[:12]])
