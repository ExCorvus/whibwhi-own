import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
d = Image(r"C:\Windows\System32\xgameruntime.dll")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_add.txt", "w")
b, e = exe.function_of(0x5bb5390)
out.write(f"exe caller fn {b:#x}-{e:#x} ({e-b} B) callers {[hex(c) for c in exe.callers(b)[:6]]}\n")
ii = list(exe.instructions(b, e))
for k, i in enumerate(ii):
    if i.mnemonic == "call" and i.op_str == "0x1dbc550":
        for p in ii[max(0, k-8):k+3]:
            out.write(f"  {p.address:#x} {p.mnemonic} {p.op_str}\n")
# Windows: all 0x89xxxxxx / 0x8007xxxx constants in AddAsync + AddResult and their direct callees
def consts(b, e):
    c = set()
    for i in d.instructions(b, e):
        for m in re.finditer(r"0x(8[0-9a-f]{7})\b", i.op_str):
            c.add(m.group(0))
    return c
for name, r in (("AddAsync", 0xee980), ("AddResult", 0xeecd0), ("GetState", 0xefbc0), ("GetLocalId", 0xef790), ("GetMaxUsers", 0xef800)):
    fr = d.function_of(r); b, e = fr
    cs = consts(b, e)
    sub = set()
    for i in d.instructions(b, e):
        if i.mnemonic in ("call", "jmp") and i.op_str.startswith("0x"):
            t = int(i.op_str, 16); ft = d.function_of(t)
            if ft and ft[1] - ft[0] < 0x2000: sub |= consts(*ft)
    out.write(f"windows {name} rva {r:#x}: consts {sorted(cs)} ; in callees {sorted(sub)}\n")
out.close()
