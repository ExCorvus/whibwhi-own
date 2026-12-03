import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\real_boot\net_hint.txt", "w")
for f in (0xf9d80, 0x18e7260, 0x1cf8f00):
    b, e = exe.function_of(f)
    cal = []
    for c in exe.reached_by(b, 1)[:10]:
        r = exe.function_of(c[0]); cal.append(f"{c[0]:#x}(fn {r[0]:#x})" if r else f"{c[0]:#x}(unlisted)")
    out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B) <- {cal}\n")
    for i in exe.instructions(b, min(e, b + 0x140)):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
