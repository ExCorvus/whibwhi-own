from oslib import *
e = exe()
for a in (0x28cedb0, 0x28cfa70, 0x28cfb80, 0x5cd3f50, 0x141d8a0, 0x4f60ab0, 0x4f60a90, 0x1330ad0, 0xc6950):
    r = dump(a)
    if r:
        b, en, lines, calls = r
        print("   calls:", ", ".join((f"{m} {t:#x}" if not isinstance(t, str) else f"icall {t.replace('qword ptr ','')}") + f"@{s:#x}" for s, m, t in calls)[:1200])
        for s in [l for l in lines if '"' in l or "IMPORT" in l][:12]:
            print("     ", s.strip()[:150])
for a in (0x28cda50, 0x28cedb0, 0x28cfa70, 0x28cfb80, 0x13307e0):
    print(a.__hex__(), "reached_by:", [(hex(x), hex(y) if y else None, hex(z) if z else None) for x, y, z in e.reached_by(a, 2)], "ptrs:", ptr_refs([a])[a])
