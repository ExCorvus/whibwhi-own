import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\pls_thunks.txt", "w")
seen = set()
def dump(f, cap=0x140):
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x60)
    if b in seen: return []
    seen.add(b)
    out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B)\n")
    calls = []
    for i in exe.instructions(b, min(e, b + cap)):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
        if i.mnemonic == "call" and i.op_str.startswith("0x"): calls.append(int(i.op_str, 16))
    return calls
for f in (0x28cb050, 0x28cafc0):
    for c in dump(f):
        if 0x55dc000 <= c <= 0x55e0000: dump(c, 0x90)
out.close()
