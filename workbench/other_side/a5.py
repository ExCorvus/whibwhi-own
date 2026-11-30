from oslib import *
import re, collections
e = exe()
cur = None
byfn = collections.defaultdict(lambda: collections.defaultdict(list))
for line in open(OUT + r"\vt_callsites.txt"):
    m = re.match(r"disp (0x[0-9a-f]+)", line)
    if m:
        cur = int(m.group(1), 16)
        continue
    m = re.match(r"\s+(0x[0-9a-f]+) in fn (0x[0-9a-f]+)", line)
    if m:
        byfn[int(m.group(2), 16)][cur].append(int(m.group(1), 16))
key = {0x220, 0x228, 0x230, 0x240, 0x248, 0x260}
rows = []
for fn, d in byfn.items():
    k = set(d) & key
    if len(k) >= 2 and (0x240 in k or 0x248 in k or 0x260 in k):
        rows.append((fn, d))
rows.sort()
with open(OUT + r"\vt_multi.txt", "w") as fh:
    for fn, d in rows:
        f = e.function_of(fn)
        s = f"fn {fn:#x} ({f[1]-f[0]} B): " + "; ".join(f"+{k:#x}@" + ",".join(hex(x) for x in v) for k, v in sorted(d.items()))
        fh.write(s + "\n")
        print(s[:230])
print(len(rows))
for a in (0x4f65820, 0x28c9730, 0x28c9910):
    print(open(OUT + f"\\fn_{a:08x}.txt").read())
