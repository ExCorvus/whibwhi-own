import re, sys
src = r"E:\third_party\amd-pal\src\core\hw\gfxip\gfx9\chip\gfx10_sq_ko_reg.h"
text = open(src, encoding="utf-8", errors="replace").read()
shift = {}; mask = {}
for m in re.finditer(r"constexpr uint32_t (SqImgSamp\w*?)Word(\d)(\w+?)(Shift|Mask)\s*=\s*(0x[0-9a-fA-F]+|\d+)", text):
    pre, w, field, kind, val = m.groups()
    (shift if kind == "Shift" else mask)[(pre, int(w), field)] = int(val, 0)
prefixes = sorted({k[0] for k in shift})
if len(sys.argv) < 2:
    print("prefixes:", prefixes); sys.exit()
pre = sys.argv[1]
words = [int(x, 16) for x in sys.argv[2:6]]
for w in range(4):
    left = words[w]; parts = []
    for (p, n, f), s in sorted(shift.items(), key=lambda kv: kv[1]):
        if p != pre or n != w: continue
        later = sorted(s2 for (p2, n2, f2), s2 in shift.items() if p2 == pre and n2 == w and s2 > s)
        mk = mask.get((p, n, f)) or (((1 << ((later[0] if later else 32) - s)) - 1) << s)
        v = (words[w] & mk) >> s
        left &= ~mk
        if v: parts.append(f"{f}={v}")
    print(f"word {w} {words[w]:08x}: " + (", ".join(parts) if parts else "all fields 0") + (f"  [bits no field names: {left:08x}]" if left else ""))

