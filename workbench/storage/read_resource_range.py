"""Read only: the program's builder of resource-range storage requests (fn 0x4ffd520, the storage device's method
+0x228 body) around its breakpoint at image+0x4ffd879. Prints the function's instructions for the agent to read.
Not part of the repository (rule 2: no disassembly listings there)."""
import sys

sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
targets = [int(a, 16) for a in sys.argv[1:]] or [0x4ffd879]
for t in targets:
    f = exe.function_of(t)
    print(f"== rva {t:#x}: function {f[0]:#x}..{f[1]:#x}" if f else f"== rva {t:#x}: no function")
    if not f:
        continue
    for ins in exe.instructions(f[0], f[1]):
        print(exe.text(ins))
