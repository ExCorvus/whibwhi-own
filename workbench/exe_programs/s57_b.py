import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s57_b.txt", "w")
for f in (0x24771a0, 0x24772f0, 0x2477a90):
    b, e = exe.function_of(f)
    out.write(f"\nfn {b:#x}-{e:#x} ({e-b} B) reached_by {[tuple(hex(x) if x else None for x in r) for r in exe.reached_by(b, 1)[:8]]}\n")
    for i in exe.instructions(b, e):
        out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
out.write("\nrefs IID_ID3D12PipelineState 0x61e06b8:\n")
for site, fn, ins in exe.rip_references(0x61e06b8)[:40]:
    r = exe.function_of(site)
    out.write(f"  {site:#x} fn {hex(r[0]) if r else None} {ins.mnemonic} {ins.op_str}\n")
out.close()
