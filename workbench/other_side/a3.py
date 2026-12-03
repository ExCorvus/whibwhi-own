from oslib import *
e = exe()
out = []
for i in range(0, 82):
    a = 0x62fc550 + 8 * i
    v = struct.unpack("<Q", e.read(a, 8))[0]
    r = v - e.image_base
    f = e.function_of(r) if 0x1000 <= r < 0x6000000 else None
    out.append(f"  {a:#x} +{8*i:#x}: {r:#x}" + (f" ({f[1]-f[0]} B)" if f else ""))
open(OUT + r"\vtable_62fc550.txt", "w").write("\n".join(out))
print("\n".join(out[40:82]))
print("reached_by 28c9960:", [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(0x28c9960, 2)])
print("ptrs:", ptr_refs([0x28c9960, 0x28c9460, 0x28c9610]))
