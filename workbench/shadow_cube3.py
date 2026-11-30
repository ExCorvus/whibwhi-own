import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
def hx(r): return [tuple(hex(x) if x else None for x in t) for t in r]
for f in (0x14a6140, 0x14a61f0, 0x14a62e0, 0xf7d7c0, 0xf7c7b0):
    r = exe.reached_by(f, 1)
    print(hex(f), "reached_by", len(r), hx(r[:8]))
print("0x5204e60 first instructions:")
for i in exe.instructions(0x5204e60, 0x5204e60 + 0x30):
    print(f"  {i.address:#x} {i.mnemonic} {i.op_str}")
