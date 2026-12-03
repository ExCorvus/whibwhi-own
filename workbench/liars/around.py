import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
n = 8
for a in [int(x, 16) for x in sys.argv[1:]]:
    f = exe.function_of(a)
    ins = exe.instructions(*f)
    i = [k for k, x in enumerate(ins) if x.address == a][0]
    print(f"--- {a:x} in fn {f[0]:x}")
    for x in ins[max(0, i - n):i + n]:
        print("  ", exe.text(x))
