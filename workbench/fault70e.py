import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70e.txt", "w")
b, e = exe.function_of(0x124a450)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B) reached_by {[tuple(hex(x) if x else None for x in r) for r in exe.reached_by(b, 2)[:10]]}\n")
for ins in exe.instructions(b, e):
    t = f"{ins.address:#x} {ins.mnemonic} {ins.op_str}"
    tg = exe.rip_target(ins) if hasattr(exe, 'rip_target') else None
    out.write(t + "\n")
out.write("\npiece 0x124a4c0:\n")
for ins in exe.instructions(0x124a4b0, 0x124a520):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.write(f"reached_by piece {[tuple(hex(x) if x else None for x in r) for r in exe.reached_by(0x124a4c0, 2)[:10]]}\n")
out.close()
