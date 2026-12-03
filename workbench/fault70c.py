import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\fault70c.txt", "w")
b, e = exe.function_of(0x161b950)
out.write(f"fn {b:#x}-{e:#x} ({e-b} B)\n")
for ins in exe.instructions(b, min(e, 0x161b9c0)):
    out.write(f"{ins.address:#x} {ins.mnemonic} {ins.op_str}\n")
vt = 0x61b1ce0
out.write("\nvtable 0x61b1ce0 entries:\n")
for i in range(12):
    out.write(f"  [{i}] {exe.read(vt + 8*i, 8)[::-1].hex()}\n")
out.write("\nrefs to vtable:\n")
for site, fn, ins in exe.rip_references(vt)[:20]:
    out.write(f"  {site:#x} fn {fn:#x} {ins.mnemonic} {ins.op_str}\n" if fn else f"  {site:#x} fn None {ins.mnemonic}\n")
out.close()
