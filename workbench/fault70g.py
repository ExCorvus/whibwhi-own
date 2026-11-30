import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70g.txt", "w")
for ret in (0xea8144, 0xea778b):
    b, e = exe.function_of(ret)
    out.write(f"\nreturn {ret:#x} in fn {b:#x}-{e:#x} ({e-b} B)\n")
    ins = list(exe.instructions(max(b, ret - 0x60), ret + 4))
    for i in ins:
        t = i.op_str
        out.write(f"{i.address:#x} {i.mnemonic} {t}\n")
out.close()
