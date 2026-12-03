from lib import *
import struct
e = exe()
def full(a, b, t):
    print(f"== {t} {a:#x}")
    for l in compact(a, b, every=True):
        if not l.endswith("int3 "):
            print("  " + l)
def fn(a, t=""):
    f = e.function_of(a)
    full(a, f[1] if f else a + 0x60, f"{t} {tuple(hex(x) for x in f) if f else None}")
# pointers to 0x539470 in data
d = e.data
base = e.image_base
for target in (0x539470, 0x6188990):
    pat = struct.pack("<Q", base + target)
    hits, i = [], d.find(pat)
    while i >= 0 and len(hits) < 10:
        # file offset -> rva
        for name, va, vs, raw, rs in e.sections:
            if raw <= i < raw + rs:
                hits.append(hex(va + i - raw))
        i = d.find(pat, i + 1)
    print("pointer to", hex(target), "at", hits)
# the slot vtable 0x6188990: first 6 entries
for k in range(6):
    v = struct.unpack("<Q", e.read(0x6188990 + 8 * k, 8))[0] - base
    print(f"  slot vtable +{8*k:#x} -> {v:#x}")
fn(0x59259c0, "slot init")
fn(0x2211b40, "current reading of a record")
fn(0x2212090, "device add")
fn(0x2211fd0, "slot group find")
fn(0x2211630, "slot has device")
