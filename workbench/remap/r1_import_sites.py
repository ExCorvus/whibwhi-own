# Remap step 1: every place in the exe that uses one of its import slots (read-only, from the user's copy).
# Output: r1_import_sites.tsv (library, function, slot, instruction address, function start or '-', instruction)
#         r1_import_summary.tsv (library, function, number of sites, number of functions)
import sys, struct, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\remap"
exe = Image(EXE)

# import slots: address of each IAT entry -> (library, function)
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
print("import slots", len(slots))

va, b = exe._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16)
        | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
keys = np.array(sorted(slots), dtype=np.int64)
cand = set()
for extra in (0, 1, 2, 4):
    t = pos + 4 + extra + disp
    for h in np.nonzero(np.isin(t, keys))[0].tolist():
        cand.add(va + h)
print("byte candidates", len(cand))

# confirm by disassembling the function each candidate lies in
by_fn = collections.defaultdict(list)
outside = []
for c in sorted(cand):
    f = exe.function_of(c)
    if f:
        by_fn[f].append(c)
    else:
        outside.append(c)
rows = []
for (begin, end), _ in by_fn.items():
    for ins in exe.instructions(begin, end):
        t = exe.rip_target(ins)
        if t in slots:
            lib, fn = slots[t]
            rows.append((lib, fn, t, ins.address, begin, f"{ins.mnemonic} {ins.op_str}"))
# candidates outside .pdata functions: decode from the small piece start if one is found
for c in outside:
    start = exe.stub_start(c)
    if start is None:
        continue
    for ins in exe.instructions(start, c + 16):
        t = exe.rip_target(ins)
        if t in slots and ins.address <= c:
            lib, fn = slots[t]
            rows.append((lib, fn, t, ins.address, -1, f"{ins.mnemonic} {ins.op_str}"))
rows = sorted(set(rows), key=lambda r: (r[0].lower(), r[1], r[3]))
with open(OUT + r"\r1_import_sites.tsv", "w") as o:
    o.write("library\tfunction\tslot\tsite\tfunction_start\tinstruction\n")
    for lib, fn, t, a, f, txt in rows:
        o.write(f"{lib}\t{fn}\t{t:#x}\t{a:#x}\t{(hex(f) if f >= 0 else '-')}\t{txt}\n")
summary = collections.defaultdict(lambda: [0, set()])
for lib, fn, t, a, f, txt in rows:
    summary[(lib, fn)][0] += 1
    summary[(lib, fn)][1].add(f)
with open(OUT + r"\r1_import_summary.tsv", "w") as o:
    o.write("library\tfunction\tsites\tfunctions\n")
    for (lib, fn) in sorted(slots.values(), key=lambda x: (x[0].lower(), x[1])):
        n, fs = summary.get((lib, fn), [0, set()])
        o.write(f"{lib}\t{fn}\t{n}\t{len(fs)}\n")
never = [k for k in slots.values() if k not in summary]
print("sites", len(rows), "imports used", len(summary), "imports with no site", len(never))
for lib, fn in never[:40]:
    print("  no site:", lib, fn)
