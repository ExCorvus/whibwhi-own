import re, pickle
objs = pickle.load(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.pkl", "rb"))
byn = {v[1]: (a, v) for a, v in objs.items()}
def text_at(vals, off, minlen=4):
    raw = b"".join((v if v is not None else 0).to_bytes(8, "little") for v in vals)[off:]
    m = re.match(rb"[A-Za-z0-9_./\\: $-]{%d,}" % minlen, raw)
    return m.group().decode() if m else None
def chain(n):
    out = []
    while n in byn:
        a, v = byn[n]; out.append(f"{n}@{a:#x} [{v[2]}]")
        m = re.search(r"of (\d+)$", v[2])
        if not m: break
        n = int(m.group(1))
    return " <- ".join(out)
for name, n in (("C", 2), ("P", 10), ("X", 26)):
    a, v = byn[n]
    print(f"{name} = object {n} at {a:#x}, first word {v[3][0]}")
    for k, val in enumerate(v[4]):
        if val in objs:
            t = text_at(objs[val][4], 0)
            if t: print(f"   +{k*8:#x} -> {val:#x}: text \"{t[:60]}\"")
print()
for n in (126, 127, 35, 24, 376, 384, 388):
    if n in byn:
        a, v = byn[n]; print(f"{n}: first word {v[3][0]}; chain: {chain(n)}")
for n, off in ((376, 0xe0), (384, 0xa0), (388, 0x100), (388, 0x120), (24, 0x40)):
    a, v = byn[n]; print(f"object {n} +{off:#x}: \"{text_at(v[4], off, 1)}\"")
