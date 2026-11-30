import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\n1_gate_flag.txt", "w")
for tgt in (0xa9438f4, 0x765a6d9):
    refs = exe.rip_references(tgt)
    out.write(f"\n== refs to {tgt:#x}: {len(refs)}\n")
    for site, fn, ins in refs[:40]:
        out.write(f"  {site:#x} fn {fn:#x} {ins.mnemonic} {ins.op_str}\n" if fn else f"  {site:#x} fn None {ins.mnemonic} {ins.op_str}\n")
out.close()
