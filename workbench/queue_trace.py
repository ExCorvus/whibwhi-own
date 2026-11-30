import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\queue_trace.txt", "w")
q = 0x5925897 + 0x1893809
out.write(f"queue global {q:#x}\n")
for site, fn, ins in exe.rip_references(q):
    r = exe.function_of(site)
    out.write(f"  {site:#x} {ins.mnemonic} {ins.op_str} fn {r[0]:#x}\n" if r else f"  {site:#x} {ins.mnemonic} {ins.op_str}\n")
    if ins.op_str.startswith("qword ptr [rip") or "lea" == ins.mnemonic:
        b, e = r if r else (site - 0x80, site + 0x20)
        for i in exe.instructions(max(b, site - 0x60), site + 8):
            t = i.op_str
            if i.mnemonic == "lea" and "rip" in t:
                x = exe.rip_target(i); t += f"   ; {x:#x}" if x else ""
            out.write(f"     {i.address:#x} {i.mnemonic} {t}\n")
out.close()
