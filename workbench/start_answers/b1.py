from lib import *
import uuid, json
e = exe()
want = {"03f0fe74": "p4 {03f0fe74}", "3e241977": "p5 accessibility", "af406016": "p15 package", "f4faf4d4": "p16 one-time",
        "973a344e": "p7 title/launch", "a4f1aee2": "p10 {a4f1aee2}", "b884675d": "p11 {b884675d}", "1b339674": "p12 {1b339674}",
        "bbfbdcc7": "p19 {bbfbdcc7}", "8836fe87": "p1 {8836fe87}", "e349bd1a": "p6 system"}
rows = json.load(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xgr_pairs.json"))
out = []
for site, wrapper, prov, iid in rows:
    site, wrapper, prov = int(site, 16), int(wrapper, 16), int(prov, 16)
    g = str(uuid.UUID(bytes_le=e.read(prov, 16)))[:8]
    if g not in want:
        continue
    b, end = e.function_of(wrapper)
    method = None
    seen = False
    for x in e.instructions(b, end):
        if x.address >= site:
            seen = True
        if seen and x.mnemonic == "call" and x.op_str.startswith("qword ptr [r") and "+ 0x" in x.op_str:
            off = int(x.op_str.split("+ 0x")[1].rstrip("]"), 16)
            if off != 0x10:
                method = off
                break
    out.append((want[g], method or -1, wrapper))
for name, m, wrapper in sorted(out):
    callers = e.reached_by(wrapper, 1)
    print(f"{name:18} +{m:#x} wrapper {wrapper:#x} callers",
          [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in callers][:5])
    for site, fn, piece in callers[:3]:
        ff = e.function_of(site)
        if not ff:
            continue
        seq = e.instructions(site, min(ff[1], site + 0x40), limit=6)
        print("      after", hex(site), " | ".join(f"{x.mnemonic} {x.op_str}" for x in seq[1:6]))
