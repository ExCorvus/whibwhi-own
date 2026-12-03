import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s7_devicetypes.txt", "w")
for base in (0x5fc6b40, 0x60d4c40, 0x614f6e0):
    out.write(f"\n--- around {base:#x}\n")
    a = base
    while a < base + 0x180:
        s = exe.cstring(a, 64)
        if len(s) >= 2 and all(32 <= ord(c) < 127 for c in s):
            refs = exe.rip_references(a)
            out.write(f"  {a:#x} '{s}' refs {len(refs)} {[hex(f) for _, f, _ in refs[:4]]}\n")
            a += len(s) + 1
        else:
            a += 1
    # pointer tables to these strings
    import struct
out.close()
