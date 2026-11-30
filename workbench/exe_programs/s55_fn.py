import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s55_fn.txt", "w")
b, e = exe.function_of(0x2479f40)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
for i in exe.instructions(b, e):
    out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
