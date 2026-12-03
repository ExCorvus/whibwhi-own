import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\colours\read1.txt", "w")
b, e = exe.function_of(0x55dcdfc)
out.write(f"wrapper fn {b:#x}-{e:#x} ({e-b} B)\n")
for i in exe.instructions(b, e):
    out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}\n")
out.write("reached by (calls and jumps, also through unlisted pieces):\n")
for site, fn, piece in exe.reached_by(b, 3):
    out.write(f"  site {site:#x} fn {hex(fn) if fn else None} piece {hex(piece) if piece else None}\n")
fb, fe = exe.function_of(0x2481d68)
out.write(f"\ncaller fn {fb:#x}-{fe:#x} ({fe-fb} B); reached by {[(hex(s), hex(f) if f else None) for s, f, p in exe.reached_by(fb, 2)][:8]}\n")
for i in exe.instructions(fb, fe):
    t = exe.rip_target(i)
    extra = ""
    if i.mnemonic == "call" and t is not None:
        imp = exe.import_at(t)
        extra = f"   ; import {imp}" if imp else ""
    out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}{extra}\n")
out.close()
