import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\colours\read2.txt", "w")
fb, fe = exe.function_of(0x5a38971)
out.write(f"second caller fn {fb:#x}-{fe:#x} ({fe-fb} B)\n")
out.write("reached by: " + str([(hex(s), hex(f) if f else None, hex(p) if p else None) for s, f, p in exe.reached_by(fb, 3)][:10]) + "\n")
for i in exe.instructions(fb, fe):
    t = exe.rip_target(i)
    extra = ""
    if t is not None and i.mnemonic == "lea":
        try:
            s = exe.cstring(t, 60)
            if len(s) >= 4 and all(32 <= ord(ch) < 127 for ch in s): extra = f'   ; text "{s}"'
        except Exception: pass
    out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}{extra}\n")
out.close()
