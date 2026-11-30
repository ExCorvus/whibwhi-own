"""Read only: the size path of the texture table's filler (fn 0x51fb680): its size function fn 0x51fbd80 and the
program's constant table of level sizes at 0x65352f0 (32 dwords). Not for the repository (a listing)."""
import sys

sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
print("table 0x65352f0:", " ".join(f"{exe.dword(0x65352f0 + 4 * i):#x}" for i in range(32)))
for a in [int(x, 16) for x in sys.argv[1:]] or [0x51fbd80]:
    f = exe.function_of(a)
    print(f"\n== fn {f[0]:#x}..{f[1]:#x}" if f else f"\n== {a:#x}: no function")
    if f:
        for ins in exe.instructions(f[0], f[1]):
            print(exe.text(ins))
