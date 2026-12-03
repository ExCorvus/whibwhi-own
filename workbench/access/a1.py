import sys, struct, uuid
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\access\a1.txt", "w")
g = uuid.UUID("3e241977-6237-41e9-8559-102c2d9983f1").bytes_le
name, va, vs, raw, rs = [s for s in exe.sections if s[0] == ".rdata"][0]
blob = exe.read(va, vs)
i = blob.find(g); places = []
while i >= 0:
    places.append(va + i); i = blob.find(g, i + 1)
out.write(f"provider id at {[hex(p) for p in places]}\n")
thunks = {}
for p in places:
    for site, fn, ins in exe.rip_references(p):
        r = exe.function_of(site)
        if r: thunks[r[0]] = r
out.write(f"{len(thunks)} functions name it\n")
for b in sorted(thunks):
    b, e = thunks[b]
    ins = list(exe.instructions(b, e))
    meth = [x.op_str for x in ins if x.mnemonic == "mov" and x.op_str.startswith("rax, qword ptr [rax + 0x")]
    by = exe.reached_by(b, 3)
    out.write(f"\nthunk fn {b:#x} ({e-b} B) method {meth}; reached by {len(by)}:\n")
    for site, fn, piece in by[:12]:
        out.write(f"   site {site:#x} fn {hex(fn) if fn else None} piece {hex(piece) if piece else None}\n")
out.close()
