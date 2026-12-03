import re, pickle, collections
objs = pickle.load(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.pkl", "rb"))
c = collections.Counter(); first = {}
for a, (kind, n, why, words, vals) in sorted(objs.items(), key=lambda x: x[1][1]):
    raw = b"".join((v if v is not None else 0).to_bytes(8, "little") for v in vals)
    for m in re.finditer(rb"[A-Za-z0-9_./\\: -]{6,}", raw):
        t = m.group().decode()
        if re.search(r"[A-Za-z]{4}", t):
            c[t] += 1; first.setdefault(t, f"{kind} {n} +{m.start():#x} ({why})")
skip = ("Visible", "Enabled", "RawText", "Style", "Alpha")
for t, k in c.most_common():
    if any(t.endswith(s) or t == s for s in skip) and len(t) < 10: continue
    print(f"{k:3d}  {t[:70]:70s} {first[t][:60]}")
