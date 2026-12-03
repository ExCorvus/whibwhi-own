import sys, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s11_msvc_region.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
def home(bb):
    p = text[bb - tva:bb - tva + 4]
    return p[:2] in (b"\x48\x89", b"\x4c\x89") and p[3] == 0x24 and p[2] in (0x5c, 0x6c, 0x74, 0x7c, 0x4c, 0x54, 0x44)
fl = sorted(set(int(exe._begins[exe._primary(i)]) for i in range(len(exe._begins))))
ms = [f for f in fl if home(f)]
out.write(f"home-store functions: {len(ms)}; first {ms[0]:#x} last {ms[-1]:#x}\n")
# clusters of home-store functions (gap > 64 KiB splits)
cl = []
s = ms[0]; p = ms[0]; n = 1
for f in ms[1:]:
    if f - p > 0x10000:
        cl.append((s, p, n)); s = f; n = 0
    p = f; n += 1
cl.append((s, p, n))
out.write("clusters (start, end, count):\n")
for a, z, n in cl:
    tot = sum(1 for f in fl if a <= f <= z)
    out.write(f"  {a:#x}-{z:#x}  {n} of {tot}\n")
# strings referenced from the main MSVC cluster
a, z = max(cl, key=lambda c: c[2])[:2]
rd = exe.section(".rdata")
va, b = exe._code()
lo, hi = a - va, z - va + 0x2000
seg = b[lo:hi]
disp = (seg[:-3].astype(np.int64) | (seg[1:-2].astype(np.int64) << 8) | (seg[2:-1].astype(np.int64) << 16) | (seg[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + a
tt = pos + 4 + disp
opc = np.zeros(len(disp), dtype=np.uint8); opc[2:] = seg[:len(disp) - 2]
sel = (opc == 0x8D) & (tt >= rd[1]) & (tt < rd[1] + rd[2])
strs = collections.OrderedDict()
for t in tt[np.nonzero(sel)[0]].tolist():
    s = exe.cstring(t, 100)
    if len(s) >= 5 and all(32 <= ord(c) < 127 for c in s):
        strs.setdefault(s, t)
out.write(f"\nstrings used from {a:#x}-{z:#x}: {len(strs)}\n")
for s, t in list(strs.items())[:120]:
    out.write(f"  {t:#x} {s}\n")
out.close()
