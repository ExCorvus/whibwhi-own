import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for target in range(0xa943880, 0xa9438d8, 4):
    refs = exe.rip_references(target)
    for site, fn, ins in refs[:6]:
        r = exe.function_of(site)
        print(hex(target), hex(site), "fn", hex(r[0]) if r else None, ins.mnemonic, ins.op_str)
