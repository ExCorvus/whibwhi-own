from oslib import *
import sys, time
e = exe()
t0 = time.time()
with open(OUT + "\\refs_" + sys.argv[1][2:] + ".txt", "w") as fh:
    for x in sys.argv[1:]:
        t = int(x, 16)
        refs = e.rip_references(t)
        fns = {}
        for site, fn, ins in refs:
            fns.setdefault(fn, []).append(f"{site:#x} {ins.mnemonic} {ins.op_str.split(',')[0]}")
        fh.write(f"refs to {t:#x}: {len(refs)} in {len(fns)} functions\n")
        print(f"refs to {t:#x}: {len(refs)} in {len(fns)} functions")
        for fn, l in sorted(fns.items()):
            f = e.function_of(fn)
            s = f"  fn {fn:#x} ({f[1]-f[0]} B): " + "; ".join(l[:4])
            fh.write(s + "\n")
            print(s[:200])
print("seconds", int(time.time() - t0))
