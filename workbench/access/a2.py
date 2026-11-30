import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\access\a2.txt", "w")
def dump(f, cap=400):
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x40)
    by = exe.reached_by(b, 2)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e-b} B){'' if r else ' (unlisted)'}; reached by {len(by)}: {[(hex(s), hex(fn) if fn else None, hex(p) if p else None) for s, fn, p in by[:8]]}\n")
    for i in exe.instructions(b, min(e, b + cap)):
        t = exe.rip_target(i); extra = ""
        if t is not None:
            imp = exe.import_at(t)
            if imp: extra = f"   ; import {imp}"
            elif i.mnemonic == "lea":
                s = exe.cstring(t, 60)
                if s and len(s) >= 4 and all(32 <= ord(c) < 127 for c in s): extra = f'   ; "{s}"'
        out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}{extra}\n")
for f in (0x5a75f80, 0x5a76030, 0x3e40c60, 0x3e41a50, 0x3e41a30, 0x3e41a70, 0x3e41ab0, 0x3e41b40):
    dump(f)
out.close()
