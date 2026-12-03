import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for f, t in ((0x5615f70, 0x55dd04c), (0x5abc960, 0x55dd04c), (0x3db13a0, 0x55de4cc), (0x3db0380, 0x55de548)):
    b, e = exe.function_of(f)
    ins = list(exe.instructions(b, e))
    idx = [i for i, x in enumerate(ins) if x.mnemonic == "call" and x.op_str == hex(0x140000000 + t)[2:] or x.op_str == hex(t)]
    print(f"fn {b:#x}-{e:#x}")
    for k in idx[:1]:
        for x in ins[max(0, k - 8):k + 14]:
            print(f"  {x.address:#x} {x.mnemonic} {x.op_str}")
