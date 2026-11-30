import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70.txt", "w")
for a in (0x22fca7a, 0x4dac5fa, 0x4fac3d7, 0x161b943, 0xeae076, 0x22f3875, 0xea8d14, 0x22fca3a):
    b, e = exe.function_of(a)
    out.write(f"stack {a:#x} in fn {b:#x}-{e:#x} ({e-b} B)\n")
b, e = exe.function_of(0xeadcd0)
out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B); callers {[hex(c) for c in exe.callers(b)]}\n")
for ins in exe.instructions(b, e):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.close()
