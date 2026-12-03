import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\other_side\m2_pool2.txt", "w")
for a, n in ((0x1722fb0, 0x40), (0x1723240, 0xd2)):
    out.write(f"\nfrom {a:#x}\n")
    for i in exe.instructions(a, a + n):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
