import sys, struct
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
data = np.frombuffer(exe.data, dtype=np.uint8)
def find_qword(v):
    pat = np.frombuffer(struct.pack("<Q", v), dtype=np.uint8)
    hits = np.nonzero(data[:-7] == pat[0])[0]
    out = []
    for h in hits.tolist():
        if bytes(data[h:h+8]) == pat.tobytes():
            out.append(h)
    return out
base = 0x140000000
secs = []
pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
n = struct.unpack_from("<H", exe.data, pe + 6)[0]
opt = struct.unpack_from("<H", exe.data, pe + 20)[0]
for i in range(n):
    o = pe + 24 + opt + 40 * i
    name = exe.data[o:o+8].rstrip(b"\0").decode()
    vsize, va, rsize, raw = struct.unpack_from("<IIII", exe.data, o + 8)
    secs.append((name, va, vsize, raw, rsize))
def rva_of(off):
    for name, va, vsize, raw, rsize in secs:
        if raw <= off < raw + rsize:
            return name, va + off - raw
    return None, None
for target in (0x13363b0, 0x1335a20, 0x5121690):
    for off in find_qword(base + target):
        name, rva = rva_of(off)
        # how many function pointers in a row before it (a vtable)
        k = 0
        while k < 64:
            v = struct.unpack_from("<Q", exe.data, off - 8 * (k + 1))[0]
            if not (base <= v < base + 0x9000000) or exe.function_of(v - base) is None:
                break
            k += 1
        print("fn %#x is held at %s rva %#x; %d function pointers before it in a row (it would be at offset %#x of a table)" % (target, name, rva, k, 8 * k))
