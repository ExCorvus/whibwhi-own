from oslib import *
import sys
e = exe()
def leaf(a, maxins=60):
    f = e.function_of(a)
    out = [f"--- {a:#x} " + (f"(pdata {f[0]:#x}..{f[1]:#x})" if f else "(no pdata)")]
    end = f[1] if f else a + 0x200
    n = 0
    for ins in e.instructions(a, end):
        line = e.text(ins)
        t = e.rip_target(ins)
        if t is not None and secname(t) not in (".text", None):
            s = text_at(t)
            if s:
                line += f'  "{s}"'
            imp = e.import_at(t)
            if imp:
                line += f"  IMPORT {imp[0]}!{imp[1]}"
        out.append(line)
        n += 1
        if n >= maxins:
            out.append("   ...")
            break
        if not f and (ins.mnemonic == "ret" or (ins.mnemonic == "jmp" and not ins.op_str.startswith("0x")) or ins.mnemonic == "int3"):
            break
        if not f and ins.mnemonic == "jmp" and ins.op_str.startswith("0x"):
            tg = int(ins.op_str, 16)
            if not (a <= tg < a + 0x200):
                break
    return out
res = []
for x in sys.argv[1:]:
    res += leaf(int(x, 16))
open(OUT + "\\leaf_" + sys.argv[1][2:] + ".txt", "w").write("\n".join(res))
print("\n".join(res))
