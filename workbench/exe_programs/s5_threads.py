import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s5_threads.txt", "w")

def iat_slot(lib_part, fn):
    pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
    rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
    while True:
        lookup, _t, _c, name, address = struct.unpack("<IIIII", exe.read(rva, 20))
        if not name:
            return None
        entry, i = lookup or address, 0
        while True:
            v = struct.unpack("<Q", exe.read(entry + 8 * i, 8))[0]
            if not v:
                break
            n = f"#{v & 0xFFFF}" if v >> 63 else exe.cstring((v & 0x7FFFFFFF) + 2)
            if n == fn and lib_part in exe.cstring(name):
                return address + 8 * i
            i += 1
        rva += 20

slot = iat_slot("processthreads", "CreateThread")
out.write(f"CreateThread slot {slot:#x}\n")
refs = exe.rip_references(slot)
out.write(f"sites using it: {len(refs)}\n")
for site, fn, ins in refs:
    b, e = exe.function_of(site)
    out.write(f"\n site {site:#x} in fn {b:#x} ({e - b} B) {ins.mnemonic}; reached_by {[(hex(s), hex(f) if f else None) for s, f, p in exe.reached_by(b, 1)[:12]]}\n")
    body = exe.instructions(b, e)
    for i in body:
        if i.address >= site - 0x40 and i.address <= site:
            t = exe.rip_target(i)
            out.write(f"   {exe.text(i)}\n")
out.close()
