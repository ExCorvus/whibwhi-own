import re, collections
blocks = {}; cur = None
for line in open("census_0424_last.txt", encoding="utf-8-sig"):
    s = line.strip()
    m = re.match(r"size (\d+): \d+ word", s)
    if m: cur = int(m.group(1)); blocks[cur] = {}; mode = "same"; continue
    if cur is None: continue
    m = re.match(r"size (\d+) word \+0x([0-9a-f]+): (\d+)( or more)? different value\(s\): (.*)", s)
    if m:
        sz = int(m.group(1)); off = int(m.group(2), 16)
        vals = re.findall(r"([0-9a-f]{8}) \((\d+)\)", m.group(5))
        blocks[sz][off] = [(v, int(c)) for v, c in vals]
        continue
    if s.startswith("+0x") and "=" in s:
        for o, v in re.findall(r"\+0x([0-9a-f]+)=([0-9a-f]{8})", s):
            blocks[cur][int(o, 16)] = [(v, -1)]
    elif not s.startswith("size"):
        if "different input layout" in s: break
import pickle; pickle.dump(blocks, open("blocks.pkl", "wb"))
def find(sz, value):
    return [f"{o:#x}" for o, vals in sorted(blocks[sz].items()) if vals and vals[0][0] == value]
for sz in sorted(blocks):
    print(sz, "words", len(blocks[sz]), "| 060201bc at", find(sz, "060201bc"), "| 00020100 at", find(sz, "00020100"), "| 07ff0000 at", find(sz, "07ff0000"), "| 004c011c at", find(sz, "004c011c")[:3], "| top@+0x5c", blocks[sz].get(0x5c, [])[:4])
