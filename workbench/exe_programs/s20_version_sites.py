import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s20_version_sites.txt", "w")
for a, back, fwd in ((0x247866b, 0x70, 0x40), (0x55e2c82, 0x50, 0x70)):
    f = exe.function_of(a)
    for i in exe.instructions(f[0], f[1]):
        if a - back <= i.address <= a + fwd:
            t = exe.rip_target(i)
            im = exe.import_at(t) if t else None
            out.write("  " + exe.text(i) + (f"   = {im[0]}!{im[1]}" if im else "") + "\n")
    out.write("\n")
out.close()
