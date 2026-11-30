import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\pls_fn.txt", "w")
b, e = exe.function_of(0x22367a0)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
for i in exe.instructions(b, e):
    line = f"{i.address:#x} {i.mnemonic} {i.op_str}"
    if "rip" in i.op_str and i.mnemonic == "lea":
        try:
            t = i.address + i.size + int(i.op_str.split("rip")[1].replace("]", "").replace(" ", "").replace("+", ""), 16)
            s = exe.cstring(t)
            if s and len(s) < 80: line += f'   ; "{s}"'
        except Exception as x: pass
    out.write(line + "\n")
out.close()
