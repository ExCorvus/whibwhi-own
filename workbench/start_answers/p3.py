from lib import *
import struct
e = exe()
base = e.image_base
def q(r): return struct.unpack("<Q", e.read(r, 8))[0]
def is_code(v): return 0x1000 <= v - base < 0x5f40000
p = 0x6187bc8
while is_code(q(p - 8)):
    p -= 8
end = 0x6187bc8
while is_code(q(end + 8)):
    end += 8
print("vtable from", hex(p), "to", hex(end), "slot of 0x539470:", (0x6187bc8 - p) // 8)
for k in range((end - p) // 8 + 1):
    print(f"  +{8*k:#x}: {q(p + 8*k) - base:#x}")
refs = e.rip_references(p)
print("vtable start referenced by", [(hex(s), hex(f), i.mnemonic + ' ' + i.op_str) for s, f, i in refs][:8])
def full(a, b, t):
    print(f"== {t} {a:#x}")
    for l in compact(a, b, every=True):
        if not l.endswith("int3 "):
            print("  " + l)
for a in (0x6aec00, 0x2211f50, 0x2211ea0, 0x2211f80):
    f = e.function_of(a)
    full(a, f[1] if f else a + 0x40, str(f))
