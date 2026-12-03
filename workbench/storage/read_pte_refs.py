import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
for g in (0x71bfb10, 0x71bfb08, 0x71bfaa8):
    refs = exe.rip_references(g)
    print(f"== {g:#x}: {len(refs)} references")
    for a, f, ins in refs[:40]:
        print(f"  fn {f:#x}  {exe.text(ins)}")
