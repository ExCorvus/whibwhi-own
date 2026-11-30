import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\pacer_public\fn_247ab10.txt", "w")
b, e = exe.function_of(0x247abde)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
for i in exe.instructions(b, e):
    out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
lines = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\pacer_public\fn_247ab10.txt").read().splitlines()
print(lines[0])
for l in lines[1:]:
    if "rip" in l or "call" in l or "r9" in l or "r8" in l or "edx" in l:
        print(l)
