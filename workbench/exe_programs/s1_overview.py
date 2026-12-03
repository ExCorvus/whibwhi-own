import sys, struct, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
d = exe.data
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s1_overview.txt", "w")
pe = struct.unpack_from("<I", d, 0x3C)[0]
opt = pe + 24
entry = struct.unpack_from("<I", d, opt + 16)[0]
sub = struct.unpack_from("<H", d, opt + 68)[0]
out.write(f"entry point rva {entry:#x}, subsystem {sub}, image base {exe.image_base:#x}\n")
dirs = opt + 112
names = ["export", "import", "resource", "exception", "security", "reloc", "debug", "arch", "globalptr", "tls",
         "loadconfig", "boundimport", "iat", "delayimport", "clr", "reserved"]
for i, n in enumerate(names):
    rva, size = struct.unpack_from("<II", d, dirs + 8 * i)
    if size:
        out.write(f"  directory {n}: rva {rva:#x} size {size:#x}\n")
out.write("\nsections (name va size raw characteristics):\n")
nsec = struct.unpack_from("<H", d, pe + 6)[0]
optsz = struct.unpack_from("<H", d, pe + 20)[0]
for i in range(nsec):
    s = opt + optsz + 40 * i
    name = d[s:s + 8].rstrip(b"\0").decode("ascii", "replace")
    vs, va, rs, raw = struct.unpack_from("<IIII", d, s + 8)
    ch = struct.unpack_from("<I", d, s + 36)[0]
    out.write(f"  {name:10} va {va:#x} vsize {vs:#x} raw {raw:#x} rsize {rs:#x} char {ch:#x}\n")
# TLS callbacks
rva, size = struct.unpack_from("<II", d, dirs + 8 * 9)
if size:
    start, end, idx, cbs = struct.unpack("<QQQQ", exe.read(rva, 32))
    out.write(f"\nTLS: data {start:#x}-{end:#x}, callbacks array {cbs:#x}\n")
    p = cbs - exe.image_base
    for k in range(32):
        v = struct.unpack("<Q", exe.read(p + 8 * k, 8))[0]
        if not v:
            break
        out.write(f"  callback {v - exe.image_base:#x}\n")
# exports
rva, size = struct.unpack_from("<II", d, dirs)
if size:
    nm, base, nf, nn, af, an, ao = struct.unpack("<IIIIIII", exe.read(rva + 12, 28))
    out.write(f"\nexports: name {exe.cstring(nm)}, {nf} functions, {nn} names\n")
    for k in range(nn):
        n = exe.cstring(exe.dword(an + 4 * k)); o = struct.unpack("<H", exe.read(ao + 2 * k, 2))[0]
        out.write(f"  {n} -> {exe.dword(af + 4 * o):#x}\n")
# load config guard / CFG
rva, size = struct.unpack_from("<II", d, dirs + 8 * 10)
out.write(f"\nload config size {size:#x}\n")
# embedded signatures in file
sigs = {"MZ+PE (embedded image)": None, "DXBC": b"DXBC", "SWF FWS": b"FWS", "SWF CWS": b"CWS", "SWF ZWS": b"ZWS",
        "Lua bytecode": b"\x1bLua", "SPIR-V": b"\x03\x02\x23\x07", "ELF": b"\x7fELF", "BIK/KB2": b"KB2",
        "RPF8": b"RPF8", "RPF7": b"RPF7", "PNG": b"\x89PNG", "DDS": b"DDS |", "zstd": b"\x28\xb5\x2f\xfd",
        "PK zip": b"PK\x03\x04", "XEX": b"XEX2", "WASM": b"\0asm", "DXIL": b"DXIL", "RIFF": b"RIFF", "OggS": b"OggS"}
out.write("\nembedded signatures (file offset, count, first ones):\n")
for n, s in sigs.items():
    if s is None:
        hits = []
        for m in re.finditer(b"MZ", d):
            o = m.start()
            if o == 0 or o + 0x40 > len(d):
                continue
            e = struct.unpack_from("<I", d, o + 0x3C)[0]
            if 0 < e < 0x1000 and d[o + e:o + e + 4] == b"PE\0\0":
                hits.append(o)
    else:
        hits = [m.start() for m in re.finditer(re.escape(s), d)]
    sec = []
    for o in hits[:6]:
        for name, va, vs, raw, rs in exe.sections:
            if raw <= o < raw + rs:
                sec.append(f"{name}+rva {va + o - raw:#x}")
                break
        else:
            sec.append(f"file {o:#x}")
    out.write(f"  {n}: {len(hits)}  {sec}\n")
out.close()
