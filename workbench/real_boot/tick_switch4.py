import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch4.txt", "w")
def hx(x): return hex(x) if x else None
d = exe.data
secs = exe.sections
def rva_of(off):
    for name, va, vs, raw, rs in secs:
        if raw <= off < raw + rs: return name, va + off - raw
    return None, None
for g in (0x7453ed4, 0x7453ed5):
    p = struct.pack("<I", g); i = d.find(p); n = 0
    out.write(f"\n== the number {g:#x} as four bytes in the file\n")
    while i >= 0 and n < 40:
        name, rva = rva_of(i)
        if name and name.startswith(".text") or name == ".text":
            r = exe.function_of(rva)
            if r:
                # print the instruction containing it
                for ins in exe.instructions(max(r[0], rva - 12), min(r[1], rva + 8)):
                    if ins.address <= rva < ins.address + ins.size:
                        out.write(f"  {ins.address:#x} fn {r[0]:#x} ({r[1]-r[0]} B): {ins.mnemonic} {ins.op_str}\n")
            else:
                out.write(f"  at {rva:#x} (no function)\n")
        n += 1; i = d.find(p, i + 1)
for f in (0x22571e0, 0x11f740):
    b, e = exe.function_of(f)
    out.write(f"\n== fn {b:#x}-{e:#x} reached_by {[tuple(hx(x) for x in r) for r in exe.reached_by(b,1)[:6]]}\n")
    for ins in exe.instructions(b, e):
        out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
out.close()
