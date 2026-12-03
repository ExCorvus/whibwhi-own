import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
names = {}
for lib, fns in exe.imports():
    pass
def show(f, n=40):
    r = exe.function_of(f); b, e = r if r else (f, f + n)
    print(f"-- {f:#x} listed={bool(r)} size={e-b}")
    for i in exe.instructions(b, min(e, b + n)):
        print(f"{i.address:#x} {i.mnemonic} {i.op_str}")
show(0x1cf8f6d + 0x51f938 - 0x0, 0)
cb = 0x1cf8f68 + 0x51f938
show(cb, 0x40)
show(0x4f942e0, 0x30)
for f in (0x1d400d0, 0x5a61140):
    r = exe.function_of(f); print(f"caller fn {r[0]:#x} size {r[1]-r[0]}; reached by", [hex(c[0]) for c in exe.reached_by(r[0], 1)[:6]])
