from oslib import *
import sys
e = exe()
vt, base = int(sys.argv[1], 16), int(sys.argv[2], 16)
n = int(sys.argv[3])
out = []
for i in range(n):
    a = struct.unpack("<Q", e.read(vt + 8 * i, 8))[0] - e.image_base
    bb = struct.unpack("<Q", e.read(base + 8 * i, 8))[0] - e.image_base if base else 0
    if not (0x1000 <= a < 0x6100000):
        out.append(f"+{8*i:#x}: (end) {a:#x}")
        break
    f = e.function_of(a)
    # first few instructions for tiny ones
    desc = ""
    if not f or f[1] - f[0] < 48:
        ins = e.instructions(a, a + 0x30)
        t = []
        for k in ins[:6]:
            t.append(f"{k.mnemonic} {k.op_str}")
            if k.mnemonic in ("ret", "jmp", "int3"):
                break
        desc = " | " + "; ".join(t)
    out.append(f"+{8*i:#x}: fn {a:#x}" + (f" ({f[1]-f[0]} B)" if f else "") + ("  [same as base]" if a == bb else (f"  [base {bb:#x}]" if base else "")) + desc[:150])
open(OUT + f"\\vt_{vt:x}.txt", "w").write("\n".join(out))
print("\n".join(out))
