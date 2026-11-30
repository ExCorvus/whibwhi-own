from lib import *
e = exe()

def around(site, before=14, after=6):
    f = e.function_of(site)
    ins = e.instructions(*f) if f else e.instructions(site - 0x60, site + 0x30)
    idx = [i for i, x in enumerate(ins) if x.address == site]
    if not idx:
        print("  (site not decoded)", hex(site)); return
    i = idx[0]
    for x in ins[max(0, i - before):i + after]:
        t = e.rip_target(x)
        line = f"  {x.address:#x} {x.mnemonic} {x.op_str}"
        if t is not None:
            imp = slots().get(t)
            s = None if imp else text_at(t)
            line += f"  ; {t:#x}" + (f" [{imp}]" if imp else "") + (f" '{s[:70]}'" if s else "")
        print(line)

print("#### CRT start 0x56a1d54 (calls GetStartupInfo wrapper and WinMain)")
show("crt", 0x56a1d54, limit=140)
print("#### who reaches 0x56a1d54", [(hex(a), hex(b) if b else None) for a, b, c in e.reached_by(0x56a1d54, 1)])
for fn in (0x5a91c30, 0x5a91c40, 0x1d109b0, 0x1d109a0, 0x55dcf74):
    f = e.function_of(fn)
    print(f"\n#### {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by",
          [(hex(a), hex(b) if b else None) for a, b, c in e.reached_by(fn, 1)][:8])
    show("fn", fn, f[1] if f else None, limit=120)
print("\n#### command-line lookup callers")
for site in (0x22103b0, 0x1e1cf22, 0x220ff33, 0x224113e, 0x2241157):
    print("site", hex(site))
    around(site)
