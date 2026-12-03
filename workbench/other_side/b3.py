from oslib import *
import sys, bisect
e = exe()
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
i = bisect.bisect_left(e._begin_list, lo)
out = []
while i < len(e._begin_list) and e._begin_list[i] < hi:
    b = int(e._begins[i]); en = int(e._ends[i])
    strs, ic, calls, glob = [], [], [], []
    for ins in e.instructions(b, en):
        t = e.rip_target(ins)
        if t is not None and secname(t) not in (".text", None):
            s = text_at(t)
            if s:
                strs.append(s)
            elif ins.mnemonic != "call" and t >= 0x7000000:
                glob.append(f"{t:#x}")
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tg = int(ins.op_str, 16)
            if not (b <= tg < en) and tg not in calls:
                calls.append(tg)
        elif ins.mnemonic == "call":
            ic.append(ins.op_str.replace("qword ptr ", ""))
    out.append(f"fn {b:#x} {en-b} B; strs {strs[:6]}; glob {sorted(set(glob))[:8]}; icalls {ic[:8]}; calls {[hex(c) for c in calls[:14]]}")
    i += 1
open(OUT + f"\\range_{lo:x}.txt", "w").write("\n".join(out))
print("\n".join(l[:300] for l in out[:int(sys.argv[3]) if len(sys.argv) > 3 else 70]))
print(len(out))
