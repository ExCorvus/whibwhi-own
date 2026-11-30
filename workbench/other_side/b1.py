from oslib import *
import numpy as np, sys
e = exe()
va, b = e._code()
def disp_sites(disp):
    pat = struct.pack("<I", disp)
    m = (b[:-3] == pat[0]) & (b[1:-2] == pat[1]) & (b[2:-1] == pat[2]) & (b[3:] == pat[3])
    hits = (np.nonzero(m)[0] + va).tolist()
    out = []
    fns = {}
    for h in hits:
        f = e.function_of(h)
        if not f:
            continue
        fns.setdefault(f, []).append(h)
    for f, hs in sorted(fns.items()):
        for ins in e.instructions(*f):
            if any(ins.address <= h < ins.address + ins.size for h in hs) and hex(disp) in ins.op_str:
                out.append((f[0], ins.address, f"{ins.mnemonic} {ins.op_str}"))
    return out
for d in [int(x, 16) for x in sys.argv[1:]]:
    r = disp_sites(d)
    with open(OUT + f"\\disp_{d:x}.txt", "w") as fh:
        for f, a, t in r:
            fh.write(f"fn {f:#x}  {a:#x}  {t}\n")
    print(f"disp {d:#x}: {len(r)} uses in {len(set(x[0] for x in r))} functions")
    for f, a, t in r[:45]:
        print(f"  fn {f:#x}  {a:#x}  {t}")
