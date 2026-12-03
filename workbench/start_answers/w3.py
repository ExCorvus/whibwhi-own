import sys, struct, uuid
exec(open("w1.py").read().split("# RTTI")[0])
d = w.data
def guid_rvas(g):
    b = uuid.UUID(g).bytes_le
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out
def q(rva):
    return struct.unpack("<Q", w.read(rva, 8))[0]
def ptr_sites(rva):
    b = struct.pack("<Q", base + rva)
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out
for n, (prov, iid) in pairs.items():
    for kind, g in (("prov", prov), ("iid", iid)):
        for r in guid_rvas(g):
            ps = ptr_sites(r)
            row = []
            for p in ps[:3]:
                row.append(f"{p:#x}: " + " ".join(hex(q(p + 8 * k) - base) if q(p + 8 * k) > base else hex(q(p + 8 * k)) for k in range(-1, 4)))
            print(f"pair {n:2} {kind} {r:#x} pointed at from {len(ps)}: {row}")
