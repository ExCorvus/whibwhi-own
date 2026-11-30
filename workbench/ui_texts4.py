import re, pickle
objs = pickle.load(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.pkl", "rb"))
def text_at(a, off, minlen=1):
    if a not in objs: return None
    raw = b"".join((v if v is not None else 0).to_bytes(8, "little") for v in objs[a][4])[off:]
    m = re.match(rb"[A-Za-z0-9_./\\: $-]{%d,}" % minlen, raw)
    return m.group().decode() if m else None
def show(a, lo, hi, label):
    if a not in objs: print(label, hex(a), "not looked at"); return
    w = objs[a][3]
    print(label, hex(a), " ".join(f"+{k*8:x}={w[k].replace('0x','')}" for k in range(lo, min(hi, len(w)))))
H = 0x2297fbc8c00
for k in range(0, 6):
    w = objs[H][3]; b = k * 8
    print(f"holder at +{k*0x40:#x}: class {w[b]}, number {w[b+1]}, +0x20 {w[b+4]}, tag {w[b+5]}, +0x30 {w[b+6]}")
X, Y = 0x2297fa0a220, 0x2297fa48000
for name, a in (("X", X), ("Y(31)", Y)):
    show(a, 0, 4, name); show(a, 0x10, 0x20, name)
    mv = objs[a][4][0x18] if a in objs else None
    print(f"   movie {mv:#x}: {'looked at' if mv in objs else 'NOT looked at'}")
    if mv in objs:
        show(mv, 0, 16, "   movie")
        d = objs[mv][4][0xf]
        print("   [movie+0x78] ->", hex(d) if d else d, "text +0xe0:", text_at(d, 0xe0) if d else None)
