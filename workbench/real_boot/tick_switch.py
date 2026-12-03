import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch.txt", "w")
def hx(x): return hex(x) if x else None
for g in (0x7453ed4, 0x7453ecc):
    refs = exe.rip_references(g)
    out.write(f"\n== references to image+{g:#x}: {len(refs)}\n")
    for site, fn, ins in refs:
        r = exe.function_of(site)
        dst = ins.op_str.split(",")[0]
        kind = "WRITE" if ("rip" in dst and ins.mnemonic not in ("cmp","test","bt")) else "read"
        out.write(f"  {site:#x} fn {hx(r[0]) if r else None} ({(r[1]-r[0]) if r else 0} B) {kind}: {ins.mnemonic} {ins.op_str}\n")
out.close()
