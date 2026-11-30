import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
b, e = exe.function_of(0x591410)
print(f"fn {b:#x}-{e:#x} ({e-b} B) reached_by {[tuple(hex(x) if x else None for x in r) for r in exe.reached_by(b, 1)[:8]]}")
for i in exe.instructions(b, e):
    if i.mnemonic == "call" or "rip" in i.op_str or "+ 0x20]" in i.op_str:
        print(f"{i.address:#x} {i.mnemonic} {i.op_str}")
for f in (0x591620, 0x5949c0, 0x622fb0):
    print(f"\nmethod {f:#x}")
    for i in exe.instructions(f, f + 0x28):
        print(f"{i.address:#x} {i.mnemonic} {i.op_str}")
