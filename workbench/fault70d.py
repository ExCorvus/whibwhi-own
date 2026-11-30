import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70d.txt", "w")
for f in (0x124a520,):
    b, e = exe.function_of(f)
    out.write(f"fn {b:#x}-{e:#x} ({e-b} B) reached_by {exe.reached_by(b, 2)[:10]}\n")
    for ins in exe.instructions(b, e):
        out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
# methods 9..11 and 0 of the class, short
for f in (0x230fa60, 0x230fae0, 0x230fb10, 0x230fb40):
    b, e = exe.function_of(f) or (f, f+0x40)
    out.write(f"\nmethod fn {b:#x}-{e:#x}\n")
    for ins in exe.instructions(b, min(e, b+0x60)):
        out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.close()
