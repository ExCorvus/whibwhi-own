import sys, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s12_regions.txt", "w")
rd = exe.section(".rdata")
va, b = exe._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16) | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
tt = pos + 4 + disp
opc = np.zeros(len(disp), dtype=np.uint8); opc[2:] = b[:len(disp) - 2]
sel = np.nonzero((opc == 0x8D) & (tt >= rd[1]) & (tt < rd[1] + rd[2]))[0]
P, T = pos[sel], tt[sel]
cache = {}
def s_at(t):
    if t not in cache:
        s = exe.cstring(int(t), 90)
        cache[t] = s if len(s) >= 6 and all(32 <= ord(c) < 127 for c in s) and sum(c.isalpha() for c in s) >= 4 else None
    return cache[t]
step = 1 << 20
for k in range(0, int(P.max()) + step, step):
    m = (P >= k) & (P < k + step)
    ts = np.unique(T[m])
    ss = [s for s in (s_at(t) for t in ts.tolist()) if s]
    if not ss:
        out.write(f"{k:#010x}: no strings\n")
        continue
    ss.sort(key=len, reverse=True)
    out.write(f"{k:#010x}: {len(ss)} strings | " + " | ".join(ss[:7]) + "\n")
out.close()
