# Read-only. 1) Every indirect call through a vtable at displacement 0x270/0x278/0x280/0x288 (device slots 78-81) or
# 0x100/0x118 (queue slots 32/35) in functions that load the device pointer 0x8759d00 or that are near the frame code.
# 2) Where fn 0x2481e90 is stored (thread start). 3) writers/readers of 0xa94390c, 0x75e0e88.
import sys
sys.path.insert(0, r"..")
import os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from rd import exe, note
from capstone.x86 import X86_OP_MEM, X86_REG_RIP

DEV = 0x8759d00
out = open("scan_device.txt", "w", encoding="utf-8")
funcs = sorted({f for a, f, i in exe.rip_references(DEV)})
out.write(f"functions naming the device pointer {DEV:#x}: {len(funcs)}\n")
want = {0x270: "slot78 SetFrameIntervalX", 0x278: "slot79 ScheduleFrameEventX", 0x280: "slot80 WaitFrameEventX",
        0x288: "slot81 frame statistics"}
for f in funcs:
    b = exe.function_of(f)
    for i in exe.instructions(b[0], b[1]):
        if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X86_OP_MEM:
            m = i.operands[0].mem
            if m.base != X86_REG_RIP and m.disp in want:
                out.write(f"  fn {f:#x}: {i.address:#x} {i.mnemonic} [{m.disp:#x}] = {want[m.disp]}\n")
for t in (0xa94390c, 0x75e0e88, 0x75de4b0):
    out.write(f"\nrefs {t:#x}:\n")
    for a, f, i in exe.rip_references(t):
        out.write(f"  {a:#x} fn {f:#x} {i.mnemonic} {i.op_str}\n")
out.close()
print("ok")
