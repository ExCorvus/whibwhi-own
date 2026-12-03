import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\pair_probe\start_callers.txt", "w")
b, e = exe.function_of(0x55e2a70)
out.write(f"fn {b:#x}-{e:#x}\n")
rb = exe.reached_by(b, 1)
out.write(f"reached_by {[tuple(hex(x) if x else None for x in r) for r in rb[:12]]}\n")
for site, fn, _ in rb[:6]:
    if not site: continue
    r = exe.function_of(site)
    lo = max(r[0], site - 0x40) if r else site - 0x40
    out.write(f"\ncall site {site:#x} in fn {r[0] if r else 0:#x} ({(r[1]-r[0]) if r else 0} B)\n")
    for i in exe.instructions(lo, site + 6):
        out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
