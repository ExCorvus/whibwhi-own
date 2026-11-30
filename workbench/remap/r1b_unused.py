import sys, struct, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
done = set()
for line in open(r"C:\Users\<user>\AppData\Local\Temp\opencode\remap\r1_import_summary.tsv").read().splitlines()[1:]:
    lib, fn, n, f = line.split("\t")
    if int(n) > 0: done.add((lib, fn))
pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
slots = {}
while True:
    lookup, _t, _c, name, address = struct.unpack("<IIIII", exe.read(rva, 20))
    if name == 0: break
    lib = exe.cstring(name); entry, i = lookup or address, 0
    while True:
        v = struct.unpack("<Q", exe.read(entry + 8 * i, 8))[0]
        if not v: break
        fn = f"#{v & 0xFFFF}" if v >> 63 else exe.cstring((v & 0x7FFFFFFF) + 2)
        slots[address + 8 * i] = (lib, fn); i += 1
    rva += 20
missing = {s: k for s, k in slots.items() if k not in done}
# absolute 64-bit pointers to the slots anywhere in the file image (sections mapped by rva)
hits = collections.defaultdict(list)
for name in (".rdata", ".data", ".text"):
    n, va, vs, raw, rs = exe.section(name)
    q = np.frombuffer(exe.data[raw:raw + rs // 8 * 8], dtype="<u8")
    for off in range(8):
        arr = np.frombuffer(exe.data[raw + off:raw + off + (rs - off) // 8 * 8], dtype="<u8").astype(np.int64) - 0x140000000
        for h in np.nonzero(np.isin(arr, np.array(list(missing), dtype=np.int64)))[0].tolist():
            hits[int(arr[h])].append((name, va + off + 8 * h))
print("missing", len(missing), "with absolute pointer", len(hits))
# group missing by library and what they look like
bylib = collections.Counter(k[0] for k in missing.values())
print(bylib.most_common())
for s, k in list(missing.items())[:0]: pass
nohit = [k for s, k in missing.items() if s not in hits]
print("no reference at all:", len(nohit))
for k in nohit[:60]: print("  ", k[0], k[1][:70])
