from oslib import *
e = exe()
print("reached_by e88f0:", [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(0xe88f0, 2)])
print("ptrs to e88f0:", ptr_refs([0xe88f0]))
# manager vtable
print("vtable 0x62fc550:")
for i in range(0, 40):
    v = struct.unpack("<Q", e.read(0x62fc550 + 8 * i, 8))[0]
    r = v - e.image_base
    if not (0x1000 <= r < 0x6000000):
        print(f"  +{8*i:#x}: {v:#x} (end)")
        break
    f = e.function_of(r)
    print(f"  +{8*i:#x}: fn {r:#x}" + (f" ({f[1]-f[0]} B)" if f else " (no pdata)"))
for a in (0x28c9960, 0x28c9460, 0xf2c460, 0x4f65910, 0x28c9610):
    r = dump(a)
    if r:
        b, en, lines, calls = r
        print("   calls:", ", ".join((f"{m} {t:#x}" if not isinstance(t, str) else f"icall {t}") + f"@{s:#x}" for s, m, t in calls)[:900])
