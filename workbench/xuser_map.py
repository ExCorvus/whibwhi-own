import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_map.txt", "w")
def strings_of(b, e):
    res = []
    for i in exe.instructions(b, e):
        if i.mnemonic != "lea" or "rip" not in i.op_str:
            continue
        t = exe.rip_target(i)
        if not t: continue
        try:
            s = exe.cstring(t)
        except Exception:
            continue
        if s and all(0x20 <= ord(c) < 0x7f for c in s) and len(s) >= 6:
            res.append(s)
    return res
for site, fn, ins in exe.rip_references(0x5f41110):
    b, e = exe.function_of(site)
    ii = list(exe.instructions(b, e))
    slot = None
    for k, i in enumerate(ii):
        if i.mnemonic == "call" and i.op_str == "0x56a2070":
            for j in range(k - 1, max(0, k - 6), -1):
                m = re.match(r"rax, qword ptr \[rax \+ (0x[0-9a-f]+)\]", ii[j].op_str)
                if ii[j].mnemonic == "mov" and m:
                    slot = m.group(1); break
            break
    out.write(f"\nthunk {b:#x} (calls method +{slot})\n")
    for c in exe.callers(b)[:8]:
        fb, fe = exe.function_of(c)
        ss = strings_of(fb, fe)
        out.write(f"  caller fn {fb:#x}-{fe:#x} ({fe-fb} B) strings: {ss[:6]}\n")
out.close()
