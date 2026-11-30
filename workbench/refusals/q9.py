import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
print("0x6159bc0 as two floats:", struct.unpack("<2f", exe.read(0x6159bc0, 8)))
