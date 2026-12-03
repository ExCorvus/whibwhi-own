import sys, struct
sys.argv = ["x"]
exec(open("w1.py").read().split("# RTTI")[0])
import uuid
d = w.data
def guid_rvas(g):
    b = uuid.UUID(g).bytes_le
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out
def q(rva):
    return struct.unpack("<Q", w.read(rva, 8))[0]
def is_code(rva):
    return any(n == ".text" and va <= rva < va + vs for n, va, vs, r, rs in w.sections)
def strings_of(fn_rva, limit=6):
    f = w.function_of(fn_rva)
    if not f:
        return []
    out = []
    for x in w.instructions(*f):
        t = w.rip_target(x)
        if t is None:
            continue
        try:
            s = w.cstring(t)
        except Exception:
            continue
        if s and len(s) > 5 and all(32 <= ord(c) < 127 for c in s):
            out.append(s[:90])
    return out[:limit]
want = {int(a) for a in sys.argv[1:]} if len(sys.argv) > 1 else None
for n, (prov, iid) in pairs.items():
    if want and n not in want:
        continue
    print(f"\n### pair {n}")
    for g in sorted(set(guid_rvas(prov) + guid_rvas(iid))):
        refs = w.rip_references(g)
        print(f"  guid {g:#x}: refs in functions {sorted(set(hex(f) for s, f, i in refs))[:8]}")
        for site, fn, ins in refs[:4]:
            f = w.function_of(site)
            for x in w.instructions(*f):
                t = w.rip_target(x)
                if t is None or x.mnemonic != "lea":
                    continue
                v = q(t)
                if is_code(v - base):
                    tbl = [q(t + 8 * k) - base for k in range(0, 6)]
                    print(f"    fn {fn:#x} lea {t:#x} -> table of code {[hex(a) for a in tbl]}")
