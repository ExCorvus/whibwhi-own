import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\shadow_cube2.txt", "w")
b, e = exe.function_of(0x56fffa0)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
ins = list(exe.instructions(b, e))
for i in ins:
    t = ""
    if "rip" in i.op_str and i.mnemonic == "lea":
        try:
            import re
            m = re.search(r"rip ([+-]) (0x[0-9a-f]+)", i.op_str)
            tgt = i.address + i.size + (int(m.group(2),16) if m.group(1)=="+" else -int(m.group(2),16))
            s = exe.cstring(tgt)
            if s and len(s) > 3 and all(32 <= ord(c) < 127 for c in s[:24]): t = f'   ; "{s[:40]}"'
        except Exception: pass
    out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}{t}\n")
out.close()
