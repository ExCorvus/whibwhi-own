# Remap step 1c: import stubs (jmp [import slot]) and who reaches them: direct calls/jumps to a stub, and
# absolute stub addresses stored in .rdata/.data (method tables). Adds to r1_import_sites.tsv.
import sys, struct, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\remap"
BASE = 0x140000000
exe = Image(EXE)

pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
slots = {}
while True:
    lookup, _t, _c, name, address = struct.unpack("<IIIII", exe.read(rva, 20))
    if name == 0:
        break
    lib = exe.cstring(name)
    entry, i = lookup or address, 0
    while True:
        v = struct.unpack("<Q", exe.read(entry + 8 * i, 8))[0]
        if not v:
            break
        fn = f"#{v & 0xFFFF}" if v >> 63 else exe.cstring((v & 0x7FFFFFFF) + 2)
        slots[address + 8 * i] = (lib, fn)
        i += 1
    rva += 20

va, b = exe._code()
n = len(b)
# every FF 25 disp32 whose target is an import slot
pos = np.nonzero((b[:-6] == 0xFF) & (b[1:-5] == 0x25))[0]
disp = (b[pos + 2].astype(np.int64) | (b[pos + 3].astype(np.int64) << 8) | (b[pos + 4].astype(np.int64) << 16)
        | (b[pos + 5].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
target = pos + va + 6 + disp
keys = np.array(sorted(slots), dtype=np.int64)
ok = np.isin(target, keys)
stubs = {}
for p, t in zip((pos[ok] + va).tolist(), target[ok].tolist()):
    # a stub stands alone: int3 filler (or a 16-byte boundary) right before it
    if p % 16 == 0 or b[p - va - 1] == 0xCC:
        stubs[p] = t
print("import stubs", len(stubs))

# direct calls/jumps to stubs
rel = (b[1:-3].astype(np.int64) | (b[2:-2].astype(np.int64) << 8) | (b[3:-1].astype(np.int64) << 16)
       | (b[4:].astype(np.int64) << 24))
rel = np.where(rel >= 1 << 31, rel - (1 << 32), rel)
site = np.arange(len(rel), dtype=np.int64) + va
dest = site + 5 + rel
skeys = np.array(sorted(stubs), dtype=np.int64)
hit = np.nonzero(((b[:-4] == 0xE8) | (b[:-4] == 0xE9)) & np.isin(dest, skeys))[0]
rows = []
for h in hit.tolist():
    a = va + h
    f = exe.function_of(a)
    if f:
        if not any(i.address == a for i in exe.instructions(*f)):
            continue
        fs = f[0]
    else:
        fs = -1
    kind = "call" if b[h] == 0xE8 else "jmp"
    t = stubs[int(dest[h])]
    lib, fn = slots[t]
    rows.append((lib, fn, t, a, fs, f"{kind} stub {int(dest[h]):#x}"))
# absolute stub addresses in data
for sec in (".rdata", ".data"):
    _n, sva, vs, raw, rs = exe.section(sec)
    for off in range(0, 8, 8):
        arr = np.frombuffer(exe.data[raw:raw + rs // 8 * 8], dtype="<u8").astype(np.int64) - BASE
        for h in np.nonzero(np.isin(arr, skeys))[0].tolist():
            s = int(arr[h])
            lib, fn = slots[stubs[s]]
            rows.append((lib, fn, stubs[s], sva + 8 * h, -2, f"pointer to stub {s:#x} in {sec}"))
with open(OUT + r"\r1c_stub_sites.tsv", "w") as o:
    o.write("library\tfunction\tslot\tsite\tfunction_start\tinstruction\n")
    for lib, fn, t, a, f, txt in sorted(rows, key=lambda r: (r[0].lower(), r[1], r[3])):
        fstr = hex(f) if f >= 0 else ("-" if f == -1 else "data")
        o.write(f"{lib}\t{fn}\t{t:#x}\t{a:#x}\t{fstr}\t{txt}\n")

# merged summary with step 1
first = collections.defaultdict(lambda: [0, set()])
for line in open(OUT + r"\r1_import_sites.tsv").read().splitlines()[1:]:
    lib, fn, t, a, f, txt = line.split("\t")
    first[(lib, fn)][0] += 1
    first[(lib, fn)][1].add(f)
second = collections.defaultdict(lambda: [0, 0, set()])
for lib, fn, t, a, f, txt in rows:
    if f == -2:
        second[(lib, fn)][1] += 1
    else:
        second[(lib, fn)][0] += 1
        second[(lib, fn)][2].add(f)
with open(OUT + r"\r1_import_summary.tsv", "w") as o:
    o.write("library\tfunction\tdirect_sites\tstub_calls\tstub_pointers_in_data\tfunctions\n")
    none = []
    for (lib, fn) in sorted(set(slots.values()), key=lambda x: (x[0].lower(), x[1])):
        d, df = first.get((lib, fn), [0, set()])
        c, p, cf = second.get((lib, fn), [0, 0, set()])
        o.write(f"{lib}\t{fn}\t{d}\t{c}\t{p}\t{len(df | cf)}\n")
        if d + c + p == 0:
            none.append((lib, fn))
print("stub rows", len(rows), "imports reached by nothing", len(none))
for k in none:
    print("  nothing:", k[0], k[1][:80])
