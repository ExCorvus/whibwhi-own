import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
vt = 0x61b1ce0
for i in range(12):
    f = int.from_bytes(exe.read(vt + 8*i, 8), "little") - 0x140000000
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x80)
    stores = [f"{ins.address:#x} {ins.op_str}" for ins in exe.instructions(b, min(e, b + 0x400)) if ins.mnemonic == "mov" and "+ 0x20]" in ins.op_str.split(",")[0]]
    calls = len([1 for ins in exe.instructions(b, min(e, b + 0x400)) if ins.mnemonic == "call"])
    print(f"[{i}] fn {b:#x} {e-b} B, calls {calls}, stores to +0x20: {stores[:4]}")
