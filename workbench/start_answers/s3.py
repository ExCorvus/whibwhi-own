from lib import *
e = exe()
for a in (0x678a350, 0x678d1bb, 0x6786da7, 0x678d2c2, 0x67e2008, 0x67e2038):
    print(hex(a), repr(text_at(a, 120)), e.read(a, 16).hex() if not text_at(a) else "")

def fn_show(fn, limit=120, note=""):
    f = e.function_of(fn)
    print(f"\n#### {note} {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by",
          [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 1)][:10])
    show("", fn, f[1] if f else fn + 0x80, limit=limit)

fn_show(0x2217c70, 40, "app state callback")
fn_show(0x2217c90, 40, "constrained callback")
fn_show(0x221edc0, 120, "main init (after argv)")
fn_show(0x2930530, 120, "caller of GetModuleFileNameA user")
# who reads/writes the context of the PLM callbacks
for target in (0x71b8c78, 0x71b8c80, 0x71b8c88, 0x71b9060, 0x71b9068, 0x7445df8, 0x7445e00):
    refs = e.rip_references(target)
    print(f"\n## refs to {target:#x}: {len(refs)}")
    for site, fn, ins in refs[:20]:
        print(f"  {site:#x} in fn {fn:#x}: {ins.mnemonic} {ins.op_str}")
