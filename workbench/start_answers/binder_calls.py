import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\start_answers\binder_calls.txt", "w")
for f in (0x6aece0,):
    b, e = exe.function_of(f)
    out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
    for i in exe.instructions(b, e):
        if i.mnemonic == "call" or "+ 0x661]" in i.op_str or ("rsp" in i.op_str and i.mnemonic == "lea"):
            out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.close()
