"""Read only: from the program's own crash dump of a port start, the texture whose level was asked for at the stop
(image+0x4ffd879): the stack of fn 0x1941b0 gives the texture handle, length and destination that fn 0x43c4850
passed; the handle's index gives the program's table entry at image+0x9c3e1d0 (0x38 bytes), filled by fn 0x51fb680.
Prints numbers only. Usage: dump_texture_entry.py dump image_base_hex. Not for the repository (reads game memory)."""
import struct
import sys

path, base = sys.argv[1], int(sys.argv[2], 16)
d = open(path, "rb").read()
sig, ver, nstreams, dir_rva = struct.unpack_from("<4sIII", d, 0)
assert sig == b"MDMP", sig
streams = {}
for i in range(nstreams):
    t, size, rva = struct.unpack_from("<III", d, dir_rva + 12 * i)
    streams.setdefault(t, []).append((size, rva))
ranges = []  # (start, size, file offset)
for size, rva in streams.get(5, []):
    n = struct.unpack_from("<I", d, rva)[0]
    for i in range(n):
        start, dsize, drva = struct.unpack_from("<QII", d, rva + 4 + 16 * i)
        ranges.append((start, dsize, drva))
for size, rva in streams.get(9, []):
    n, base_rva = struct.unpack_from("<QQ", d, rva)
    off = base_rva
    for i in range(n):
        start, dsize = struct.unpack_from("<QQ", d, rva + 16 + 16 * i)
        ranges.append((start, dsize, off))
        off += dsize
print(f"streams {sorted(streams)}; memory ranges {len(ranges)}")


def read(addr, n):
    for start, size, off in ranges:
        if start <= addr and addr + n <= start + size:
            return d[off + addr - start: off + addr - start + n]
    return None


def q(addr):
    b = read(addr, 8)
    return struct.unpack("<Q", b)[0] if b else None


exc = streams.get(6)
size, rva = exc[0]
tid = struct.unpack_from("<I", d, rva)[0]
code = struct.unpack_from("<I", d, rva + 8)[0]
eaddr = struct.unpack_from("<Q", d, rva + 8 + 16)[0]
ctx_size, ctx_rva = struct.unpack_from("<II", d, rva + 8 + 0x98)
ctx = d[ctx_rva: ctx_rva + ctx_size]
rsp = struct.unpack_from("<Q", ctx, 0x98)[0]
rip = struct.unpack_from("<Q", ctx, 0xF8)[0]
print(f"exception {code:#x} at image+{eaddr - base:#x} (rip image+{rip - base:#x}), thread {tid}, rsp {rsp:#x}")
ret1, ret2 = q(rsp + 0x138), q(rsp + 0x1A8)
print(f"[rsp+0x138] = image+{(ret1 or 0) - base:#x} (expect 0x19421d); [rsp+0x1a8] = image+{(ret2 or 0) - base:#x} "
      f"(expect 0x43c4bdd)")
handle, length, dest = q(rsp + 0x190), q(rsp + 0x188), q(rsp + 0x180)
print(f"fn 0x43c4850's registers saved by fn 0x1941b0: r12 (texture handle) {handle:#x}, rsi (length) {length:#x}, "
      f"rdi (destination) {dest:#x}")
hw = read(handle, 16)
print("handle's first 16 bytes:", hw.hex(" ") if hw else "not in the dump")
if hw:
    idx = struct.unpack_from("<I", hw, 0)[0] & 0xFFF
    e = read(base + 0x9C3E1D0 + idx * 0x38, 0x38)
    print(f"table index {idx}; entry:", e.hex(" ") if e else "not in the dump")
    if e:
        w1 = struct.unpack_from("<Q", e, 0)[0]
        print(f"  word 1 {w1:#018x}: width {(w1 & 0x3fff) + 1}, height {((w1 >> 14) & 0x3fff) + 1}, "
              f"bits 28-31 {(w1 >> 28) & 0xf}, mip field {(w1 >> 32) & 7}, format {(w1 >> 35) & 0x7f}, "
              f"depth/array {((w1 >> 42) & 0x7ff) + 1}, kind {(w1 >> 53) & 3}, bits 56-58 {(w1 >> 56) & 7}, "
              f"bit 59 {(w1 >> 59) & 1}")
        desc = e[8:0x16]
        print("  description (entry+8..+0x16):", desc.hex(" "), f"; byte +0xc {desc[0xc]:#x} (bit 4 = the tiled way)")
        words18 = struct.unpack_from("<4H", e, 0x18)
        words20 = struct.unpack_from("<4H", e, 0x20)
        print(f"  +0x16 {struct.unpack_from('<H', e, 0x16)[0]} (64 KiB pages); start pages {words18}; page counts {words20}; "
              f"+0x28 {struct.unpack_from('<H', e, 0x28)[0]}; +0x2a {struct.unpack_from('<H', e, 0x2a)[0]}; "
              f"+0x2c size {struct.unpack_from('<I', e, 0x2c)[0]:#x}; +0x30 {struct.unpack_from('<H', e, 0x30)[0]:#x}")
