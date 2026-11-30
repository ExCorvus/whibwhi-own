from oslib import *
import sys
e = exe()
def info(a):
    f = e.function_of(a)
    if not f:
        # no pdata: decode a short piece
        ins = e.instructions(a, a + 0x60)
        txt = []
        for i in ins[:14]:
            txt.append(f"{i.mnemonic} {i.op_str}")
            if i.mnemonic in ("ret", "jmp"):
                break
        return None, "piece: " + "; ".join(txt)[:200], []
    b, en = f
    calls, strs, ic = [], [], []
    for ins in e.instructions(b, en):
        t = e.rip_target(ins)
        if t is not None and secname(t) not in (".text", None):
            s = text_at(t)
            if s:
                strs.append(s)
            imp = e.import_at(t)
            if imp:
                strs.append("IMPORT " + imp[1])
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tg = int(ins.op_str, 16)
            if not (b <= tg < en) and tg not in calls:
                calls.append(tg)
        elif ins.mnemonic == "call":
            ic.append(ins.op_str.replace("qword ptr ", ""))
    return (b, en), f"{en-b} B; strs {strs[:8]}; icalls {ic[:10]}", calls
roots = [int(x, 16) for x in sys.argv[2:]]
maxd = int(sys.argv[1])
seen = set()
out = []
def walk(a, d):
    if a in seen:
        return
    seen.add(a)
    f, s, calls = info(a)
    out.append("  " * d + f"fn {a:#x}: {s}" + (f"; calls {[hex(c) for c in calls[:40]]}" if calls else ""))
    if d < maxd:
        for c in calls[:40]:
            walk(c, d + 1)
for r in roots:
    walk(r, 0)
name = OUT + f"\\walk_{roots[0]:x}.txt"
open(name, "w").write("\n".join(out))
print("\n".join(l[:330] for l in out[:60]))
print(len(out), "lines ->", name)
