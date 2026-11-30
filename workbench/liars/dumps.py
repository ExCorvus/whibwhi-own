import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for a in [int(x, 16) for x in sys.argv[1:]]:
    f = exe.function_of(a)
    b, e = f if f else (a, a + 0x300)
    with open(f"{OUT}\\fn_{b:x}.txt", "w") as fh:
        for ins in exe.instructions(b, e):
            fh.write(exe.text(ins) + "\n")
    print(hex(a), hex(b), hex(e), e - b)
