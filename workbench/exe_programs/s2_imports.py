import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s2_imports.txt", "w")
total = 0
for lib, fns in exe.imports():
    out.write(f"{lib} ({len(fns)}): {', '.join(fns)}\n")
    total += len(fns)
out.write(f"\ntotal {total}\n")
# raw dump of special sections
for name in (".retplne", ".voltbl", ".xbld"):
    for s in exe.sections:
        if s[0] == name:
            raw = exe.data[s[3]:s[3] + s[4]]
            nz = raw.rstrip(b"\0")
            out.write(f"\n{name} va {s[1]:#x}: {len(nz)} non-zero bytes\n")
            txt = "".join(chr(c) if 32 <= c < 127 else "." for c in nz[:0x700])
            for i in range(0, len(txt), 120):
                out.write("  " + txt[i:i + 120] + "\n")
out.close()
