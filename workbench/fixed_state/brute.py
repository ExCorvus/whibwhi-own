import re, sys
from regs import regs, decode
words = [int(a, 16) for a in sys.argv[1:]]
pref = re.compile(r"^(PA_|DB_|CB_|SPI_|VGT_|SX_|GE_|IA_)")
for w in words:
    hits = []
    for r, fields in regs.items():
        if not pref.match(r): continue
        cov = 0; used = 0
        for sh, mk, f in fields:
            cov |= mk
            if w & mk: used += 1
        if (w & ~cov & 0xffffffff) == 0 and used >= 2 and len(fields) >= 3:
            hits.append((len(fields) - used, r))
    hits.sort()
    print(f"{w:08x}: " + "; ".join(r for _, r in hits[:14]) + (f" (+{len(hits)-14})" if len(hits) > 14 else ""))
