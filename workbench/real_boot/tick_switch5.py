import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch5.txt", "w")
def hx(x): return hex(x) if x else None
out.write("== fn 0x2247940 around the object at image+0x7453ec0\n")
for ins in exe.instructions(0x2247940, 0x2247a40):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.write(f"reached_by {[tuple(hx(x) for x in r) for r in exe.reached_by(0x2247940,1)[:6]]}\n")
for f in (0x1d67570, 0x1d5d040, 0x22572d0, 0x1cfb220, 0x2257d20):
    b, e = exe.function_of(f)
    out.write(f"\n== fn {b:#x}-{e:#x} reached_by {[tuple(hx(x) for x in r) for r in exe.reached_by(b,1)[:8]]}\n")
    for ins in exe.instructions(b, min(e, b + 0x170)):
        out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.close()
