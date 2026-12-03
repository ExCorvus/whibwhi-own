import struct
p = r"T:\765d4d61-7386-444c-89a1-74efd6c64b10.dmp"
d = open(p, "rb").read()
sig, ver, n, rva = struct.unpack_from("<IIII", d, 0)
print("signature", d[:4])
base = None; exc = None
for i in range(n):
    t, size, off = struct.unpack_from("<III", d, rva + 12 * i)
    if t == 4:
        cnt = struct.unpack_from("<I", d, off)[0]
        for m in range(cnt):
            o = off + 4 + m * 108
            b, sz = struct.unpack_from("<QI", d, o)
            nrva = struct.unpack_from("<I", d, o + 20)[0]
            ln = struct.unpack_from("<I", d, nrva)[0]
            name = d[nrva + 4:nrva + 4 + ln].decode("utf-16le", "replace")
            if name.lower().endswith("game_scarlett_master.exe"): base = (b, sz)
    if t == 6:
        tid = struct.unpack_from("<I", d, off)[0]
        code, flags, rec, addr, npar = struct.unpack_from("<IIQQI", d, off + 8)
        info = struct.unpack_from("<4Q", d, off + 8 + 32)
        exc = (tid, code, addr, npar, info)
print("exe base", hex(base[0]) if base else None)
if exc:
    tid, code, addr, npar, info = exc
    where = f"image+{addr - base[0]:#x}" if base and base[0] <= addr < base[0] + base[1] else hex(addr)
    print(f"exception {code:#x} at {where}, thread {tid}, parameters {[hex(x) for x in info[:npar]]}")
