import sys, struct, uuid
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for a in (0x615b0b0, 0x615c130, 0x615c1b0, 0x615c140, 0x615c150):
    print(hex(a), struct.unpack("<4I", exe.read(a, 16)))
print("IID 0x61e0648:", uuid.UUID(bytes_le=bytes(exe.read(0x61e0648, 16))))
