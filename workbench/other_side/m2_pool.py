import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\other_side\m2_pool.txt", "w")
for f in (0x3b530, 0x1722f80, 0x1723220, 0x1723240, 0x1722f20):
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x60)
    out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B)\n")
    for i in exe.instructions(b, min(e, b + 0x90)):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
