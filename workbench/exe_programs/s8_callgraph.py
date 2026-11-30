import sys, struct, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s8_callgraph.txt", "w")
va, b = exe._code()
# function begins (primary) for each pdata entry
begins = exe._begins
ends = exe._ends
prim = np.array([exe._begins[exe._primary(i)] for i in range(len(begins))], dtype=np.int64)
fbeg = np.unique(prim)
out.write(f"functions (primary pdata starts): {len(fbeg)}\n")

def owner(addrs):
    i = np.searchsorted(begins, addrs, side="right") - 1
    ok = (i >= 0) & (addrs < ends[np.clip(i, 0, None)])
    o = np.where(ok, prim[np.clip(i, 0, None)], -1)
    return o

# direct calls and jumps E8/E9 rel32 whose target is a function begin
rel = (b[1:-3].astype(np.int64) | (b[2:-2].astype(np.int64) << 8) | (b[3:-1].astype(np.int64) << 16) | (b[4:].astype(np.int64) << 24))
rel = np.where(rel >= 1 << 31, rel - (1 << 32), rel)
site = np.arange(len(rel), dtype=np.int64) + va
tgt = site + 5 + rel
m = ((b[:-4] == 0xE8) | (b[:-4] == 0xE9))
idx = np.nonzero(m)[0]
t = tgt[idx]
isf = np.isin(t, fbeg)
src = owner(site[idx][isf])
dst = t[isf]
keep = src >= 0
src, dst = src[keep], dst[keep]
# rip-relative lea/mov of a function begin inside code (function pointers taken in code)
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16) | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
lsrc, ldst = [], []
for extra in (0,):
    tt = pos + 4 + extra + disp
    # 48 8D 05/0D/15/1D/25/2D/35/3D (lea r64,[rip+]) and 4C 8D ..
    modrm = np.zeros(len(disp), dtype=np.uint8); modrm[1:] = b[:len(disp) - 1]
    opc = np.zeros(len(disp), dtype=np.uint8); opc[2:] = b[:len(disp) - 2]
    rex = np.zeros(len(disp), dtype=np.uint8); rex[3:] = b[:len(disp) - 3]
    sel = (opc == 0x8D) & ((rex & 0xF0) == 0x40) & ((modrm & 0xC7) == 0x05) & np.isin(tt, fbeg)
    j = np.nonzero(sel)[0]
    o = owner(pos[j])
    k = o >= 0
    lsrc, ldst = o[k], tt[j][k]
out.write(f"direct call/jump edges: {len(src)}, code-taken function addresses (lea): {len(lsrc)}\n")
# function pointers stored in data (.rdata/.data): 8-byte values equal to imagebase+begin
ptr_in_data = collections.Counter()
data_sites = {}
fset = set(fbeg.tolist())
for name in (".rdata", ".data"):
    n, sva, svs, raw, rs = exe.section(name)
    arr = np.frombuffer(exe.data[raw:raw + rs // 8 * 8], dtype="<u8").astype(np.int64) - exe.image_base
    j = np.nonzero(np.isin(arr, fbeg))[0]
    for jj in j.tolist():
        ptr_in_data[int(arr[jj])] += 1
    data_sites[name] = (sva, j, arr[j])
out.write(f"function addresses stored in data: {sum(ptr_in_data.values())} (distinct {len(ptr_in_data)})\n")
np.savez(O + r"\graph.npz", src=src, dst=dst, lsrc=lsrc, ldst=ldst, fbeg=fbeg,
         dsite_r=data_sites[".rdata"][1] * 8 + data_sites[".rdata"][0], dval_r=data_sites[".rdata"][2],
         dsite_d=data_sites[".data"][1] * 8 + data_sites[".data"][0], dval_d=data_sites[".data"][2])
called = set(dst.tolist()) | set(ldst.tolist()) | set(ptr_in_data)
out.write(f"functions never referenced directly, by lea, or from data: {len(fset - called)}\n")
out.close()
