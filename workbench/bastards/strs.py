import sys
from h import *
for a in [int(x, 16) for x in sys.argv[1:]]:
    f = im.function_of(a)
    if not f:
        print(hex(a), "no pdata"); continue
    out = []
    for ins in im.instructions(f[0], f[1]):
        t = im.rip_target(ins)
        if t is not None:
            s = strat(t)
            if s:
                out.append(s)
    print(hex(f[0]), hex(f[1] - f[0]), sorted(set(out))[:25])
