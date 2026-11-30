import sys
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
va, b = exe._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16) | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
for target in (0x71bfb10,):
    seen = set()
    for extra in (0, 1, 2, 4):
        for h in np.nonzero(pos + 4 + extra + disp == target)[0].tolist():
            at = va + h
            for back in (2, 3, 4):
                start = at - back
                ins = list(exe.instructions(start, start + 16, limit=1))
                if ins and ins[0].address == start and ins[0].size == back + 4 + extra and exe.rip_target(ins[0]) == target:
                    if start not in seen:
                        seen.add(start)
                        f = exe.function_of(start)
                        print(f"{exe.text(ins[0])}   fn {f[0]:#x}" if f else f"{exe.text(ins[0])}   (no .pdata function)")
