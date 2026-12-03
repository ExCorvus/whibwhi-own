import sys, struct, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
g = struct.pack("<IHH", 0x37e56907, 0x2f10, 0x41e8) + bytes([0xb7,0x2f,0x36,0xed,0xb1,0x85,0x33,0x1a])
d = exe.data
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\real_boot\net_thunks.txt", "w")
i = d.find(g); places = []
while i >= 0:
    places.append(i); i = d.find(g, i + 1)
out.write(f"provider id at file offsets {[hex(p) for p in places]}\n")
for off in places:
    rva = None
    for name, va, vs, raw, rs in exe.sections:
        if raw <= off < raw + rs: rva = va + off - raw
    if rva is None: continue
    refs = exe.rip_references(rva)
    out.write(f"rva {rva:#x}: {len(refs)} references\n")
    seen = set()
    for site, fn, ins in refs:
        r = exe.function_of(site)
        if not r or r[0] in seen: continue
        seen.add(r[0]); b, e = r
        offs = []
        for x in exe.instructions(b, e):
            m = re.search(r"qword ptr \[rax \+ (0x[0-9a-f]+)\]", x.op_str)
            if m and x.mnemonic == "mov" and x.op_str.startswith("rax"): offs.append(m.group(1))
        callers = exe.reached_by(b, 1)[:8]
        cs = []
        for c in callers:
            site_c = c[0]; f = exe.function_of(site_c)
            cs.append(f"{site_c:#x}(fn {f[0]:#x})" if f else f"{site_c:#x}(unlisted)")
        out.write(f"  thunk fn {b:#x} ({e-b} B) method {offs} <- {cs}\n")
out.close()
