import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\access\a4.txt", "w")
tb, te = [(s[1], s[1] + s[2]) for s in exe.sections if s[0] == ".text"][0]
def code(v): return tb <= v - 0x140000000 < te
a = 0x6558a48
while code(struct.unpack("<Q", exe.read(a - 8, 8))[0]): a -= 8
out.write(f"method table starts at {a:#x}\n")
n = 0
while code(struct.unpack("<Q", exe.read(a + 8 * n, 8))[0]) and n < 40:
    v = struct.unpack("<Q", exe.read(a + 8 * n, 8))[0] - 0x140000000
    r = exe.function_of(v)
    out.write(f"  +{8*n:#04x} fn {v:#x} ({(r[1]-r[0]) if r else '?'} B)\n"); n += 1
refs = exe.rip_references(a)
out.write(f"table address taken at {[(hex(s), hex(f) if f else None) for s, f, i in refs[:8]]}\n")
for f in (0x3e412b0,):
    b, e = exe.function_of(f)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e-b} B); reached by {[(hex(s), hex(fn) if fn else None) for s, fn, p in exe.reached_by(b, 2)[:6]]}\n")
    for i in exe.instructions(b, e):
        out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}\n")
for s, f, i in refs[:3]:
    if f:
        b, e = exe.function_of(f)
        out.write(f"\n== maker fn {b:#x}-{e:#x} ({e-b} B); reached by {[(hex(x), hex(fn) if fn else None) for x, fn, p in exe.reached_by(b, 2)[:6]]}\n")
        for ins in exe.instructions(b, min(e, b + 0x140)):
            t = exe.rip_target(ins); extra = ""
            if t is not None and ins.mnemonic == "lea":
                st = exe.cstring(t, 60)
                if st and len(st) >= 4 and all(32 <= ord(c) < 127 for c in st): extra = f'   ; "{st}"'
            out.write(f"  {ins.address:#x} {ins.mnemonic} {ins.op_str}{extra}\n")
out.close()
