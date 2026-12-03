import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_map3.txt", "w")
for f in (0x2211390, 0x2212b00, 0x2211400, 0x2219490, 0x5886050, 0x59257e0, 0x1dbc550, 0x5615ef0, 0x3db0530, 0x3db0380):
    b, e = exe.function_of(f)
    out.write(f"\n===== fn {b:#x}-{e:#x} ({e-b} B) callers {[hex(c) for c in exe.callers(b)[:6]]}\n")
    for i in exe.instructions(b, e):
        t = i.op_str
        if i.mnemonic == "lea" and "rip" in t:
            r = exe.rip_target(i)
            if r:
                try:
                    s = exe.cstring(r)
                    if s and all(0x20 <= ord(c) < 0x7f for c in s) and len(s) > 5: t += f'   ; "{s}"'
                    else: t += f"   ; {r:#x}"
                except Exception: t += f"   ; {r:#x}"
        out.write(f"{i.address:#x} {i.mnemonic} {t}\n")
out.close()
