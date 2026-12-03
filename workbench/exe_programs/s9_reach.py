import sys, collections, bisect
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
g = np.load(O + r"\graph.npz")
out = open(O + r"\s9_reach.txt", "w")
fbeg = g["fbeg"]
begins, ends = exe._begins, exe._ends
prim = np.array([exe._begins[exe._primary(i)] for i in range(len(begins))], dtype=np.int64)
size = collections.Counter()
for bb, ee, p in zip(begins.tolist(), ends.tolist(), prim.tolist()):
    size[p] += ee - bb

adj = collections.defaultdict(set)
for s, d in zip(g["src"].tolist(), g["dst"].tolist()):
    adj[s].add(d)
for s, d in zip(g["lsrc"].tolist(), g["ldst"].tolist()):
    adj[s].add(d)
# pointer runs in data
sites = np.concatenate([g["dsite_r"], g["dsite_d"]]); vals = np.concatenate([g["dval_r"], g["dval_d"]])
o = np.argsort(sites); sites, vals = sites[o].tolist(), vals[o].tolist()
runs = []  # (start, end, list)
i = 0
while i < len(sites):
    j = i
    while j + 1 < len(sites) and sites[j + 1] == sites[j] + 8:
        j += 1
    runs.append((sites[i], sites[j] + 8, vals[i:j + 1]))
    i = j + 1
rstarts = [r[0] for r in runs]
# rip-relative lea into data, by owner function
va, b = exe._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16) | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
tt = pos + 4 + disp
modrm = np.zeros(len(disp), dtype=np.uint8); modrm[1:] = b[:len(disp) - 1]
opc = np.zeros(len(disp), dtype=np.uint8); opc[2:] = b[:len(disp) - 2]
rex = np.zeros(len(disp), dtype=np.uint8); rex[3:] = b[:len(disp) - 3]
lo = exe.section(".rdata")[1]; hi = exe.section(".data")[1] + exe.section(".data")[2]
sel = (opc == 0x8D) & ((rex & 0xF0) == 0x40) & ((modrm & 0xC7) == 0x05) & (tt >= lo) & (tt < hi)
j = np.nonzero(sel)[0]
ii = np.searchsorted(begins, pos[j], side="right") - 1
ok = (ii >= 0) & (pos[j] < ends[np.clip(ii, 0, None)])
own = np.where(ok, prim[np.clip(ii, 0, None)], -1)
vt_edges = 0
for f, t in zip(own.tolist(), tt[j].tolist()):
    if f < 0:
        continue
    k = bisect.bisect_right(rstarts, t) - 1
    if k >= 0 and runs[k][0] <= t < runs[k][1]:
        first = (t - runs[k][0]) // 8
        for d in runs[k][2][first:first + 256]:
            adj[f].add(d); vt_edges += 1
out.write(f"pointer runs in data: {len(runs)}; edges from code to a pointer run: {vt_edges}\n")

def reach(roots):
    seen = set(roots); st = list(roots)
    while st:
        x = st.pop()
        for y in adj.get(x, ()):
            if y not in seen:
                seen.add(y); st.append(y)
    return seen

roots = {"entry 0x56a1ec8": [0x56a1ec8], "tls 0x55dd4f4": [0x55dd4f4], "tls 0x55e2ebc": [0x55e2ebc]}
threads = [0x442fa80, 0x221c1f0, 0x2215a60, 0x23cefb0, 0x28c70a0, 0x2a8b060, 0x2a8b700, 0x33a45c0, 0x3da3d60, 0x41ea2b0,
           0x41f18b0, 0x5b94c00, 0x43b1350, 0x3a1a180, 0x3a1a500, 0x41ec190, 0x25785c0, 0x2592c40, 0x2217090, 0x2481e90,
           0x5b6bf10, 0x41eb4f0, 0x5c60800, 0x43adc30, 0x2218c60, 0x25a56f0, 0x55e8b00, 0x2215ea0]
for t in threads:
    f = exe.function_of(t)
    roots[f"thread {t:#x}"] = [f[0] if f else t]
sets = {k: reach(v) for k, v in roots.items()}
allr = set().union(*sets.values())
cnt = collections.Counter()
for s in sets.values():
    for x in s:
        cnt[x] += 1
out.write(f"functions: {len(fbeg)}; reached from any root: {len(allr)} ({sum(size[x] for x in allr) / 1e6:.1f} MB of code)\n\n")
out.write("root: reached functions / code MB / reached ONLY from this root (functions, MB)\n")
for k, s in sets.items():
    only = [x for x in s if cnt[x] == 1]
    out.write(f"  {k:22} {len(s):7} {sum(size[x] for x in s) / 1e6:6.2f}   only {len(only):6} {sum(size[x] for x in only) / 1e6:6.2f}\n")
un = [x for x in fbeg.tolist() if x not in allr]
out.write(f"\nnot reached from any root: {len(un)} functions, {sum(size[x] for x in un) / 1e6:.1f} MB\n")
# where the unreached code lies, per 4 MiB
bk = collections.Counter(); bt = collections.Counter()
for x in fbeg.tolist():
    bt[x >> 22] += size[x]
for x in un:
    bk[x >> 22] += size[x]
for k in sorted(bt):
    out.write(f"  {k << 22:#010x} unreached {bk[k] / max(1, bt[k]):4.2f} of {bt[k] / 1e6:5.2f} MB\n")
import pickle
pickle.dump({k: sorted(v) for k, v in sets.items()}, open(O + r"\reach_sets.pkl", "wb"))
pickle.dump(dict(adj), open(O + r"\adj.pkl", "wb"))
out.close()
