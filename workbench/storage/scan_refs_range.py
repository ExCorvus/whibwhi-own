"""Read only: every instruction of the program that names an address in [lo, hi) rip-relative, also in code without
.pdata (byte scan of the code section). Usage: scan_refs_range.py lo hi  (hex rvas). Prints the instruction and its
function. Not for the repository (a listing)."""
import sys
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
va, b = exe._code()
disp = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64) << 8) | (b[2:-1].astype(np.int64) << 16)
        | (b[3:].astype(np.int64) << 24))
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
pos = np.arange(len(disp), dtype=np.int64) + va
seen = set()
rows = []
for extra in (0, 1, 2, 4):
    tgt = pos + 4 + extra + disp
    for h in np.nonzero((tgt >= lo) & (tgt < hi))[0].tolist():
        at = va + h
        for back in (2, 3, 4, 5):
            start = at - back
            ins = list(exe.instructions(start, start + 16, limit=1))
            if ins and ins[0].address == start and ins[0].size == back + 4 + extra:
                t = exe.rip_target(ins[0])
                if t is not None and lo <= t < hi and start not in seen:
                    seen.add(start)
                    f = exe.function_of(start)
                    rows.append((start, f"{exe.text(ins[0])}   " + (f"fn {f[0]:#x}" if f else "(no .pdata function)")))
for _, r in sorted(rows):
    print(r)
