import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

m = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
print("reached_by 0x4e64eb0", [(hex(s), f and hex(f), p and hex(p)) for s, f, p in m.reached_by(0x4e64eb0)])
for ins in m.instructions(0x4e64eb0, 0x4e64f40):
    print(m.text(ins))
print("--- fn 0x4e64b10 tail")
f = m.function_of(0x4e64b10)
print(f and (hex(f[0]), hex(f[1])))
for ins in m.instructions(0x4e64bd8, f[1] if f else 0x4e64ec0):
    print(m.text(ins))
