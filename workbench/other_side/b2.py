from oslib import *
import sys
e = exe()
# usage: b2.py before after site site ...
before, after = int(sys.argv[1]), int(sys.argv[2])
out = []
for x in sys.argv[3:]:
    site = int(x, 16)
    f = e.function_of(site)
    ins = e.instructions(*f)
    idx = next(i for i, k in enumerate(ins) if k.address == site)
    out.append(f"--- site {site:#x} in fn {f[0]:#x} ({f[1]-f[0]} B)")
    for k in ins[max(0, idx - before): idx + after + 1]:
        line = e.text(k)
        t = e.rip_target(k)
        if t is not None and secname(t) not in (".text", None):
            s = text_at(t)
            if s:
                line += f'  "{s}"'
            imp = e.import_at(t)
            if imp:
                line += f"  IMPORT {imp[1]}"
        out.append(" ".join(line.split()))
open(OUT + "\\ctx_" + sys.argv[3][2:] + ".txt", "w").write("\n".join(out))
print("\n".join(out))
