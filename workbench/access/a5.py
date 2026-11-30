import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\access\a5.txt", "w")
for f in (0x3e40d10, 0x3e40e40, 0x3e40cb0, 0xb59dc0, 0x530d580):
    r = exe.function_of(f); b, e = r if r else (f, f + 0x40)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e-b} B); reached by {[(hex(s), hex(fn) if fn else None) for s, fn, p in exe.reached_by(b, 2)[:6]]}\n")
    for i in exe.instructions(b, min(e, b + 0x130)):
        t = exe.rip_target(i); extra = ""
        if t is not None and i.mnemonic == "lea":
            st = exe.cstring(t, 60)
            if st and len(st) >= 4 and all(32 <= ord(c) < 127 for c in st): extra = f'   ; "{st}"'
        out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}{extra}\n")
out.close()
