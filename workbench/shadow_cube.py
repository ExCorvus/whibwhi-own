import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\shadow_cube.txt", "w")
for f in (0x14a62e0, 0x14a61f0, 0x14a6140):
    b, e = exe.function_of(f)
    out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B)\n")
    for i in exe.instructions(b, e):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
b, e = exe.function_of(0x5204e60)
out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B) callers {len(exe.callers(b))}\n")
out.close()
print(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\shadow_cube.txt").read().count("\n"))
