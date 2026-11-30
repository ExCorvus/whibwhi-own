"""Read only: the function holding a return address of the stop's unwind, from its start up to a little past the
return address (the call and what prepares its arguments)."""
import sys

sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
for a in sys.argv[1:]:
    t = int(a, 16)
    f = exe.function_of(t)
    if not f:
        print(f"== {t:#x}: no function")
        continue
    print(f"== return {t:#x} in function {f[0]:#x}..{f[1]:#x}")
    for ins in exe.instructions(f[0], min(f[1], t + 0x40)):
        mark = "   <== return here" if ins.address == t else ""
        print(exe.text(ins) + mark)
