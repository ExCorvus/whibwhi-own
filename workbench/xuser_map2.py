import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_map2.txt", "w")
for f in (0x5615f70, 0x5616820, 0x3db13a0, 0x3db1140, 0x3db0380):
    b, e = exe.function_of(f)
    out.write(f"\n===== fn {b:#x}-{e:#x} ({e-b} B)\n")
    for i in exe.instructions(b, e):
        t = i.op_str
        if i.mnemonic == "lea" and "rip" in t:
            r = exe.rip_target(i)
            if r:
                try:
                    s = exe.cstring(r)
                    if s and all(0x20 <= ord(c) < 0x7f for c in s) and len(s) > 5:
                        t += f'   ; "{s}"'
                    else:
                        t += f"   ; data {r:#x}"
                except Exception:
                    t += f"   ; {r:#x}"
        out.write(f"{i.address:#x} {i.mnemonic} {t}\n")
out.close()
