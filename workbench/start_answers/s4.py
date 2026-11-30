from lib import *
e = exe()
def full(a, b, title):
    print(f"== {title} {a:#x}..{b:#x}")
    for l in compact(a, b, every=True):
        if l.endswith("int3 "):
            continue
        print("  " + l)
full(0x2217c70, 0x2217d50, "PLM callbacks")
for fn in (0x2218180, 0x22181f0, 0x2217d50, 0x2217de0, 0x2217f50, 0x2218080, 0x2218090):
    f = e.function_of(fn)
    full(fn, f[1] if f else fn + 0x60, f"fn {tuple(hex(x) for x in f) if f else None}")
