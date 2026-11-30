import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
b = exe.read(0x615c1c0, 4)
print("bytes at 0x615c1c0:", list(b), "-> dwords (sign-extended):", [x - 256 if x > 127 else x for x in b])
