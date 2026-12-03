import sys, struct, uuid
exec(open("w4.py").read().split("for n, (prov")[0])
def q(rva):
    return struct.unpack("<Q", w.read(rva, 8))[0]
def ptr_sites(rva):
    b = struct.pack("<Q", base + rva)
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out
def col_name(vt_slot):
    # walk back over code pointers to the vtable start; the qword before it is the COL
    p = vt_slot
    for _ in range(200):
        v = q(p - 8) - base
        if not (0x1000 <= v < 0x30f000):
            break
        p -= 8
    col = q(p - 8) - base
    try:
        sig, off, cd, td = struct.unpack("<IIII", w.read(col, 16))
    except Exception:
        return p, None
    if sig != 1:
        return p, None
    return p, w.cstring(td + 0x10)[:150]
for n, (prov, iid) in pairs.items():
    r = guid_rvas(prov)[0]
    getters = set()
    for h in raw_refs(r):
        if 0x13000 <= h < 0x16000:
            start = h - 3  # lea rax,[rip+x] is 7 bytes; h is the displacement
            getters.add(start)
    for g in sorted(getters):
        for ps in ptr_sites(g)[:3]:
            vt, name = col_name(ps)
            print(f"pair {n:2} provider getter {g:#x}: in vtable {vt:#x} slot {(ps - vt) // 8} class {name}")
