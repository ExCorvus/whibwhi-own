from oslib import *
import sys, subprocess
e = exe()
t = int(sys.argv[1], 16)
rb = e.reached_by(t, 2)
callers = sorted(set(y for x, y, z in rb if y))
print(len(callers), "callers of", hex(t), ":", " ".join(hex(c) for c in callers))
open(OUT + f"\\callers_{t:x}.txt", "w").write(" ".join(hex(c) for c in callers))
