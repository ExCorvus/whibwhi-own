import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
print("fmt:", repr(exe.cstring(0x28cb002 - 7 + 7 + 0x3eb1a19 - 7 + 0)), )
print("fmt at 0x28caffb:", repr(exe.cstring(0x28caffb + 7 + 0x3eb1a19)))
b, e = exe.function_of(0x55e09a0)
print(f"thunk fn {b:#x}-{e:#x}")
for i in exe.instructions(b, e):
    print(f"{i.address:#x} {i.mnemonic} {i.op_str}")
# callers of fn 0x28cafc0 with their string args
for site, fn, _ in exe.reached_by(0x28cafc0, 1)[:6]:
    print("caller site", hex(site) if site else None, "fn", hex(fn) if fn else None)
