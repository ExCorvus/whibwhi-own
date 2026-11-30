from lib import *
e = exe()
for t in (0x71b6360, 0x71b6358):
    r = e.rip_references(t)
    print(hex(t), [(hex(s), hex(f)) for s, f, i in r])
    for s, f, i in r[:8]:
        ff = e.function_of(s)
        strs = [l.split(";", 1)[1] for l in compact(ff[0], ff[1]) if "'" in l][:6]
        rb = [(hex(a), hex(b) if b else None) for a, b, c in e.reached_by(f, 0)][:4]
        print("   fn", hex(f), "reached by", rb, strs)
