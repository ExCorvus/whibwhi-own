import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for target in (0xa9438cc, 0xa9438d0):
    print("target", hex(target))
    for site, fn, ins in exe.rip_references(target):
        dst = ins.op_str.split(",")[0]
        if ins.mnemonic.startswith("mov") and "rip" in dst:
            r = exe.function_of(site)
            print("  write", hex(site), "fn", hex(r[0]) if r else None, ins.mnemonic, ins.op_str)
