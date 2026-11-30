import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
base = 0x140000000
for rva in range(0x6597b20, 0x6597c50, 8):
    v = struct.unpack("<Q", exe.read(rva, 8))[0]
    off = v - base
    if 0 <= off < 0x9000000:
        f = exe.function_of(off)
        kind = ("fn start" if f and f[0] == off else ("inside fn %#x" % f[0] if f else "no .pdata (a piece?)"))
        print("%#x: image+%#x  %s" % (rva, off, kind))
    else:
        print("%#x: %#x (not an image address)" % (rva, v))
