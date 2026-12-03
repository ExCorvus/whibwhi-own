from oslib import *
e = exe()
for a in (0x4f657a0, 0x5716780, 0x2a8bfc0, 0x847c00, 0x4533010, 0x28049d0, 0x4ffd520, 0x4f658c0, 0x4f21b40, 0x28cb7d0, 0x2a8b060):
    r = dump(a)
    if r:
        b, en, lines, calls = r
        print("   calls:", ", ".join((f"{m} {t:#x}" if not isinstance(t, str) else f"icall {t.replace('qword ptr ','')}") + f"@{s:#x}" for s, m, t in calls)[:1500])
        strs = [l for l in lines if '"' in l or "IMPORT" in l]
        for s in strs[:12]:
            print("     ", s.strip()[:150])
print(open(OUT + r"\fn_04f657a0.txt").read())
print("reached_by 5716780:", [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(0x5716780, 2)])
print("ptrs:", ptr_refs([0x5716780, 0x4f657a0, 0x2a8bfc0]))
print("reached_by 4f657a0:", [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(0x4f657a0, 2)])
