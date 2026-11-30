import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70b.txt", "w")
for f in (0xea8c90, 0xea8d40):
    b, e = exe.function_of(f)
    out.write(f"fn {b:#x}-{e:#x} ({e-b} B); callers {[hex(c) for c in exe.callers(b)][:12]}\n")
    for ins in exe.instructions(b, e):
        out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
    out.write("\n")
for r in exe.reached_by(0xea8c90, 2)[:20]:
    out.write(f"reached_by {r}\n")
out.close()
