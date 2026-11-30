import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser1.txt", "w")
guid = struct.pack("<IHH", 0x01acd177, 0x91f9, 0x4763) + bytes([0xa3,0x8e,0xcc,0xbb,0x55,0xce,0x32,0xe0])
d = exe.data
offs = []
i = d.find(guid)
while i >= 0:
    offs.append(i); i = d.find(guid, i + 1)
out.write(f"guid at file offsets {[hex(o) for o in offs]}\n")
for name, va, vs, raw, rs in exe.sections:
    for o in offs:
        if raw <= o < raw + rs:
            rva = va + o - raw
            out.write(f"{name} rva {rva:#x}\n")
            for site, fn, ins in exe.rip_references(rva)[:20]:
                r = exe.function_of(site)
                out.write(f"  ref {site:#x} {ins.mnemonic} {ins.op_str} fn {r[0]:#x}-{r[1]:#x}\n" if r else f"  ref {site:#x}\n")
out.close()
