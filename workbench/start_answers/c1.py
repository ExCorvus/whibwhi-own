from lib import *
e = exe()
def fn_show(fn, limit=140, note=""):
    f = e.function_of(fn)
    rb = [(hex(a), hex(b) if b else None, hex(c) if c else None) for a, b, c in e.reached_by(fn, 1)][:10]
    refs = [(hex(s), hex(ff)) for s, ff, i in e.rip_references(fn)][:6] if not rb else []
    print(f"\n#### {note} {fn:#x} {tuple(hex(x) for x in f) if f else None} reached by {rb} addr-taken {refs}")
    show("", fn, f[1] if f else fn + 0x80, limit=limit)
for fn, note in [(0x2219490, "silent-add result callback"), (0x2211c80, "user change callback"),
                 (0x2211390, "user +0x60 caller"), (0x2211400, "user +0x70 caller"), (0x2212b00, "user +0x50 caller"),
                 (0x59257e0, "registers user change + device callbacks"), (0x6aece0, "per-pad reading update"),
                 (0x2211830, "slot op A"), (0x2211930, "slot op B"), (0x2211fd0, "slot find"), (0x2212030, "list find"),
                 (0x2212090, "slot add"), (0x2211ea0, "slot op C"), (0x2211f50, "slot op D")]:
    fn_show(fn, note=note)
