# Read-only: every call through an object in the named functions, with the instructions before it (to pin the object).
import os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, "..")
from rd import exe, note
from capstone.x86 import X86_OP_MEM, X86_REG_RIP, X86_OP_REG

o = open("objcalls.txt", "w", encoding="utf-8")
for a in sys.argv[1:]:
    f = exe.function_of(int(a, 16))
    ins = exe.instructions(f[0], f[1])
    o.write(f"== fn {f[0]:#x}\n")
    for k, i in enumerate(ins):
        if i.mnemonic in ("call", "jmp") and i.operands and (
                (i.operands[0].type == X86_OP_MEM and i.operands[0].mem.base != X86_REG_RIP)
                or i.operands[0].type == X86_OP_REG):
            o.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}\n")
            for j in ins[max(0, k - 6):k]:
                o.write(f"        {j.address:#x} {j.mnemonic} {j.op_str}{note(j)}\n")
o.close()
print("ok")
