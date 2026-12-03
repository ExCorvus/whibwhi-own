import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\shadow_cube4.txt", "w")
b, e = exe.function_of(0x34beb0)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
for i in exe.instructions(b, e):
    out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
l = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\shadow_cube4.txt").read().splitlines()
print(l[0], len(l))
pat = re.compile(r"0x300000|0x80000000|0x80300000|\b(or|and|test|bt|bts|shr|shl|lea)\b.*\b(0x48|0x40|8|4|2|0x10|0x20|0x80|0x100|0x200|0x400|0x800)\b$|call ")
n = 0
for x in l[1:]:
    if pat.search(x):
        print(x); n += 1
        if n > 90: break
