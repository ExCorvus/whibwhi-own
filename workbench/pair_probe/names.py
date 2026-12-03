import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
d = Image(r"C:\Windows\System32\xgameruntime.dll")
def strs(b, e):
    res = []
    for i in d.instructions(b, e):
        if i.mnemonic == "lea" and "rip" in i.op_str:
            r = d.rip_target(i)
            if not r: continue
            try: s = d.cstring(r)
            except Exception: s = None
            if s and len(s) >= 6 and all(0x20 <= ord(c) < 0x7f for c in s): res.append(s)
    return res
for name, vt in (("system",0x324228),("state reporting",0x31a2f0),("{03f0fe74}",0x31d800),("{3e241977}",0x316260),("{973a344e}",0x3242f8)):
    found = []
    for k in range(3, 40):
        f = int.from_bytes(d.read(vt + 8*k, 8), "little") - d.image_base if hasattr(d, "image_base") else None
        if f is None or f <= 0 or f > 0x1000000: break
        fr = d.function_of(f)
        if not fr: continue
        ss = strs(*fr)
        if not ss:
            for i in d.instructions(*fr):
                if i.mnemonic in ("call","jmp") and i.op_str.startswith("0x"):
                    ft = d.function_of(int(i.op_str,16))
                    if ft:
                        ss = strs(*ft)
                        if ss: break
        if ss: found.append(f"+{k*8:#x}: {ss[0][:70]}")
    print(f"== {name}: {len(found)} methods named"); [print("  ", x) for x in found[:6]]
