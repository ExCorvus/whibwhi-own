import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s21_obj8759d00.txt", "w")
refs = exe.rip_references(0x8759d00)
out.write(f"refs to 0x8759d00: {len(refs)}\n")
for s, f, i in refs[:12]:
    out.write(f"  {s:#x} fn {f:#x}: {i.mnemonic} {i.op_str}\n")
f = exe.function_of(0x2478440)
for i in exe.instructions(f[0], f[1]):
    if 0x2478560 <= i.address <= 0x2478628:
        t = exe.rip_target(i); im = exe.import_at(t) if t else None
        out.write("  " + exe.text(i) + (f"  = {im[0]}!{im[1]}" if im else "") + "\n")
out.write("\nfn 0x55dea0c:\n")
for i in exe.instructions(0x55dea0c, 0x55dea0c + 0x80, limit=30):
    t = exe.rip_target(i); im = exe.import_at(t) if t else None
    out.write("  " + exe.text(i) + (f"  = {im[0]}!{im[1]}" if im else "") + "\n")
    if i.mnemonic == "ret": break
out.close()
