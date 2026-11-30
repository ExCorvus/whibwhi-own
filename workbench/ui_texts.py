import re
src = r"C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.txt"
objs = {}
for l in open(src, encoding="utf-8-sig"):
    m = re.match(r"\[boot\]\s+(object|memory) (\d+) at (0x[0-9a-f]+) \((.*?)\): (.*)", l)
    if not m: continue
    words = m.group(5).split()
    if words and words[0].isdigit(): words = words[2:]
    vals = []
    for w in words:
        if w.startswith("image+"): vals.append(None)
        else:
            try: vals.append(int(w, 16))
            except ValueError: vals.append(None)
    objs[int(m.group(3), 16)] = (m.group(1), int(m.group(2)), m.group(4), words, vals)
import pickle
pickle.dump(objs, open(r"C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.pkl", "wb"))
out = []
for a, (kind, n, why, words, vals) in sorted(objs.items(), key=lambda x: x[1][1]):
    raw = b"".join((v if v is not None else 0).to_bytes(8, "little") for v in vals)
    for m in re.finditer(rb"[A-Za-z0-9_./\\: -]{5,}", raw):
        t = m.group().decode()
        if re.search(r"[A-Za-z]{3}", t):
            out.append(f"{kind} {n} at {a:#x} +{m.start():#x}: \"{t}\"  ({why})")
print(len(objs), "places;", len(out), "texts")
for o in out[:60]: print(o)
