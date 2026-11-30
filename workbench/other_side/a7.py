from oslib import *
e = exe()
for a in (0x13307e0, 0x28cda50):
    r = dump(a)
    if r:
        b, en, lines, calls = r
        print("   calls:", ", ".join((f"{m} {t:#x}" if not isinstance(t, str) else f"icall {t.replace('qword ptr ','')}") + f"@{s:#x}" for s, m, t in calls)[:1800])
        for s in [l for l in lines if '"' in l or "IMPORT" in l][:12]:
            print("     ", s.strip()[:150])
with open(OUT + r"\refs_a7.txt", "w") as fh:
    for t in (0x79f6d70, 0x79f6d78, 0x9c3e088, 0x9c3e080, 0x9c3e090):
        refs = e.rip_references(t)
        fh.write(f"refs to {t:#x}: {len(refs)}\n")
        print(f"refs to {t:#x}: {len(refs)}")
        for site, fn, ins in refs:
            s = f"  {site:#x} fn {fn:#x}  {ins.mnemonic} {ins.op_str}"
            fh.write(s + "\n")
            print(s)
