import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\access\a3.txt", "w")
def listing(b, e):
    for i in exe.instructions(b, e):
        t = exe.rip_target(i); extra = ""
        if t is not None:
            imp = exe.import_at(t)
            if imp: extra = f"   ; import {imp}"
            elif i.mnemonic == "lea":
                s = exe.cstring(t, 60)
                if s and len(s) >= 4 and all(32 <= ord(c) < 127 for c in s): extra = f'   ; "{s}"'
        out.write(f"  {i.address:#x} {i.mnemonic} {i.op_str}{extra}\n")
b, e = exe.function_of(0x3e40e80)
by = exe.reached_by(b, 3)
out.write(f"== worker fn {b:#x}-{e:#x} ({e-b} B); reached by {[(hex(s), hex(f) if f else None, hex(p) if p else None) for s, f, p in by[:10]]}\n")
listing(b, e)
# stored addresses of the functions without static callers
name, va, vs, raw, rs = [s for s in exe.sections if s[0] == ".rdata"][0]
blob = exe.read(va, vs)
for f in (0x5a75f80, 0x3e40e80, 0x3e41c00, 0x3e40bd0, 0x3e40ce0):
    p = struct.pack("<Q", 0x140000000 + f); i = blob.find(p); hits = []
    while i >= 0 and len(hits) < 6:
        hits.append(va + i); i = blob.find(p, i + 1)
    refs = [(hex(s), hex(fn) if fn else None) for s, fn, ins in exe.rip_references(f)[:6]]
    r = exe.function_of(f)
    out.write(f"\n{f:#x}: listed {bool(r)}; stored as a full address at {[hex(h) for h in hits]}; address taken at {refs}; reached by {[(hex(s), hex(fn) if fn else None) for s, fn, pc in exe.reached_by(f, 2)[:6]]}\n")
for f in (0x3e41c00, 0x3e40bd0, 0x3e40ce0, 0x5a75fd0, 0x5a75ff0):
    r = exe.function_of(f); b, e = r if r else (f, f + 0x60)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e-b} B)\n"); listing(b, min(e, b + 0x120))
out.close()
