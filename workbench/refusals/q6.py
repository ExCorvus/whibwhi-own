import sys, struct, uuid
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
print("desc 0x615c190:", struct.unpack("<4I", exe.read(0x615c190, 16)))
for a in (0x61e0668, 0x61ecfa0, 0x61e0658):
    print("IID", hex(a), uuid.UUID(bytes_le=bytes(exe.read(a, 16))))
