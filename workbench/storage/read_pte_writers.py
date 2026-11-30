import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
cands = [0x3ab6e0, 0x221b910, 0x4f8f0a0, 0x5238590, 0x5238830, 0x5238960, 0xf2c470, 0x1e6c110, 0xf7c90, 0x221b7d0, 0x221ba60, 0x4f8f330, 0x5238780]
for c in cands:
    f = exe.function_of(c)
    if not f:
        print(f"== {c:#x}: no function"); continue
    ins = list(exe.instructions(f[0], f[1]))
    print(f"== fn {f[0]:#x}..{f[1]:#x} ({len(ins)} instructions)")
    for i in ins:
        t = exe.text(i)
        if re.search(r"\+ 8\]|\+ 0x8\]|0x71bfb10|0x71bfb08|0x71bfb18|0x9e1dad0", t) or (i.mnemonic.startswith("mov") and re.search(r"qword ptr \[r\w+ \+ r\w+\*8\], r", t)):
            print("   " + t)
