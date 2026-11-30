import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch3.txt", "w")
def hx(x): return hex(x) if x else None
for g in range(0x7453ea0, 0x7453ee8):
    refs = exe.rip_references(g)
    if not refs: continue
    out.write(f"\n== image+{g:#x}: {len(refs)} reference(s)\n")
    for site, fn, ins in refs[:40]:
        r = exe.function_of(site)
        out.write(f"  {site:#x} fn {hx(r[0]) if r else None} ({(r[1]-r[0]) if r else 0} B): {ins.mnemonic} {ins.op_str}\n")
b, e = exe.function_of(0x5930) or (0x5930, 0x5960)
out.write(f"\n== fn {b:#x}-{e:#x}\n")
for ins in exe.instructions(b, min(e, b + 0x60)):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.close()
