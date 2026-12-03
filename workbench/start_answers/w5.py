import sys, struct, uuid
exec(open("w4.py").read().split("for n, (prov")[0])
def q(rva):
    return struct.unpack("<Q", w.read(rva, 8))[0]
def is_code(rva):
    return 0x1000 <= rva < 0x30f000
def strs(fn, depth=2, seen=None):
    seen = seen if seen is not None else set()
    if fn in seen or depth < 0:
        return set()
    seen.add(fn)
    f = w.function_of(fn)
    rng = f if f else (fn, fn + 0x200)
    out = set()
    for x in w.instructions(*rng):
        t = w.rip_target(x)
        if t is not None:
            try:
                s = w.cstring(t)
                if s and ("\\" in s or "Impl" in s) and all(32 <= ord(c) < 127 for c in s):
                    out.add(s[-70:])
            except Exception:
                pass
            if x.mnemonic == "lea" and 0x310000 <= t < 0x435000 and is_code(q(t) - base):
                for k in range(0, 40):
                    m = q(t + 8 * k) - base
                    if not is_code(m):
                        break
                    out |= strs(m, depth - 1, seen)
        if x.mnemonic in ("call", "jmp") and x.op_str.startswith("0x"):
            out |= strs(int(x.op_str, 16), depth - 1, seen)
    return out
for n, (prov, iid) in pairs.items():
    r = guid_rvas(prov)[0]
    sites = [h for h in raw_refs(r) if 0x13000 <= h < 0x16000]
    for s in sites:
        ins = w.instructions(s - 4, s + 0x60, limit=20)
        calls = [int(x.op_str, 16) for x in ins if x.mnemonic in ("call", "jmp") and x.op_str.startswith("0x")]
        found = set()
        for c in calls[:2]:
            found |= strs(c, depth=3)
        print(f"pair {n:2} provider site {s:#x} calls {[hex(c) for c in calls[:2]]}: {sorted(found)[:8]}")
