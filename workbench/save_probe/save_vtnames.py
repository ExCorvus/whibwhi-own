import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
d = Image(r"C:\Windows\System32\xgameruntime.dll")
lines = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\save_probe\probe_vt.txt").read().splitlines()
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\save_probe\save_vtnames.txt", "w")
def strs(b, e):
    res = []
    for i in d.instructions(b, e):
        if i.mnemonic == "lea" and "rip" in i.op_str:
            r = d.rip_target(i)
            if not r: continue
            try: s = d.cstring(r)
            except Exception: s = None
            if s and len(s) >= 5 and all(0x20 <= ord(c) < 0x7f for c in s): res.append(s)
    return res
part = 0
for l in lines:
    if "interface" in l and "QueryApiImpl" in l:
        part += 1; out.write(f"\n## interface {part}\n"); continue
    m = re.match(r"\s+vt \+(0x[0-9a-f]+) = rva (0x[0-9a-f]+)", l)
    if not m or part != 1: continue
    slot, r = m.group(1), int(m.group(2), 16)
    fr = d.function_of(r)
    b, e = fr if fr else (r, r + 0x100)
    ss = strs(b, e)
    rets = [i.op_str for i in d.instructions(b, min(e, b + 0x60)) if i.mnemonic == "mov" and i.op_str.startswith("eax, 0x")]
    if not ss:
        # one level down: direct calls / jmps
        for i in d.instructions(b, e):
            if i.mnemonic in ("call", "jmp") and i.op_str.startswith("0x"):
                t = int(i.op_str, 16); ft = d.function_of(t)
                if ft:
                    s2 = strs(*ft)
                    if s2: ss = ["via " + hex(t) + ": " + s2[0]] + s2[1:3]; break
    out.write(f"+{slot} rva {r:#x} ({e-b} B) eax-consts {rets[:3]} strings {ss[:3]}\n")
out.close()

