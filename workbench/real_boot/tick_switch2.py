import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch2.txt", "w")
def hx(x): return hex(x) if x else None
out.write(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\real_boot\tick_switch.txt").read())
b, e = exe.function_of(0x2257700)
out.write(f"\n== fn {b:#x}-{e:#x}\n")
for ins in exe.instructions(b, e):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
def up(f, depth, seen):
    if depth > 4 or f in seen: return
    seen.add(f)
    for r in exe.reached_by(f, 1)[:12]:
        site, fn, extra = r
        rr = exe.function_of(fn) if fn else None
        out.write(f"{'  '*depth}fn {f:#x} <- site {hx(site)} in fn {hx(fn)} ({(rr[1]-rr[0]) if rr else 0} B) {hx(extra) if extra else ''}\n")
        if fn: up(fn, depth+1, seen)
out.write("\n== who reaches fn 0x2257700 (4 levels)\n")
up(0x2257700, 0, set())
out.close()
