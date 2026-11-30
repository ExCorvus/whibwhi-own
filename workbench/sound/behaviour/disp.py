# Finds instructions whose memory operand has a given (non-rip) displacement; prints function, text, writes?
# Usage: python disp.py out.txt 0x3cea8 0x3cebb ...   (read-only on the program file)
import sys
import numpy as np
from rd import exe, note
from capstone.x86 import X86_OP_MEM, X86_REG_RIP


def scan(value):
    va, b = exe._code()
    d = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16)
         | (b[3:].astype(np.int64) << 24))
    hits = np.nonzero(d == value)[0]
    funcs = {}
    for h in hits.tolist():
        f = exe.function_of(va + h)
        if f:
            funcs.setdefault(f, []).append(va + h)
    out = []
    for f, sites in sorted(funcs.items()):
        seen = set()
        for start in sorted(set(sites)):
            pass
        # disassemble the .pdata range(s) containing the sites
        import bisect
        ranges = set()
        for s in sites:
            i = bisect.bisect_right(exe._begin_list, s) - 1
            ranges.add((int(exe._begins[i]), int(exe._ends[i])))
        for b0, e0 in sorted(ranges):
            for ins in exe.instructions(b0, e0):
                for k, op in enumerate(ins.operands):
                    if op.type == X86_OP_MEM and op.mem.base != X86_REG_RIP and op.mem.disp == value:
                        w = k == 0 and len(ins.operands) > 1 and not ins.mnemonic.startswith(("cmp", "test", "bt", "push", "ucom", "vucom", "comis", "vcomis"))
                        out.append((f[0], ins.address, "W" if w else "r", f"{ins.mnemonic} {ins.op_str}"))
    return out


if __name__ == "__main__":
    with open(sys.argv[1], "w", encoding="utf-8") as o:
        for a in sys.argv[2:]:
            v = int(a, 16)
            res = scan(v)
            o.write(f"== displacement {v:#x}: {len(res)} instructions in {len(set(r[0] for r in res))} functions\n")
            for f, a2, w, t in res:
                o.write(f"  fn {f:#9x}  {a2:#9x} {w} {t}\n")
            o.write("\n")
    print("ok")
