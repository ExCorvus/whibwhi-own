from lib import *
e = exe()
for fn in (0x2217de0, 0x2217f50, 0x2218080, 0x2217b80):
    r = e.reached_by(fn, 1)
    print(f"\n## reached {fn:#x}: {[(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in r]}")
# the args at each call of the state setter / waiter
for fn in (0x2217de0, 0x2217f50):
    for site, f, piece in e.reached_by(fn, 0):
        ff = e.function_of(site)
        ins = e.instructions(*ff) if ff else e.instructions(site - 0x30, site + 8)
        prev = [x for x in ins if site - 0x14 <= x.address < site]
        print(f"  {fn:#x} at {site:#x}: " + " | ".join(f"{x.mnemonic} {x.op_str}" for x in prev[-3:]))
# who refers to the context object (0x71b8c78) or its state byte region
print("\n## refs 0x71b8c78 +0x3d0 (0x71b9048) and the message ring")
for t in (0x71b9048, 0x71b9030, 0x71b9038, 0x71b9040, 0x71b9050, 0x71b9058, 0x71b9008, 0x71b9000, 0x71b8ff8, 0x6188928):
    refs = e.rip_references(t)
    print(f"  {t:#x}: {[(hex(s), hex(f), i.mnemonic + ' ' + i.op_str) for s, f, i in refs[:12]]}")
for fn in (0x22187b0, 0x5aa2f10, 0x5bf9a40):
    f = e.function_of(fn)
    show(f"user of ctx {tuple(hex(x) for x in f)}", fn, f[1], limit=90)
