import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s16_vms.txt", "w")
RD = exe.section(".rdata")
def strings_of(f, depth=1, seen=None):
    seen = seen if seen is not None else set()
    if f in seen:
        return []
    seen.add(f)
    r = exe.function_of(f)
    if not r:
        return []
    got, calls = [], []
    for i in exe.instructions(r[0], r[1]):
        t = exe.rip_target(i)
        if t is not None and RD[1] <= t < RD[1] + RD[2] and i.mnemonic == "lea":
            s = exe.cstring(t, 70)
            if len(s) >= 4 and all(32 <= ord(c) < 127 for c in s) and sum(c.isalpha() for c in s) >= 3:
                got.append(s)
        if i.mnemonic == "call" and i.op_str.startswith("0x"):
            calls.append(int(i.op_str, 16))
    if depth > 0:
        for c in calls[:80]:
            got += strings_of(c, depth - 1, seen)
    return got
for f in (0x54ea1a0, 0x5cc3120, 0x61d090, 0x1055e90, 0x4e80070, 0x1e34880, 0x45e4960, 0x3c2b800, 0x4082060,
          0x5b4c5b0, 0x137e80, 0x138040, 0x5211e10, 0x1591a20):
    r = exe.function_of(f)
    callers = exe.reached_by(f, 1)
    ss = strings_of(f, 1)
    uniq = list(dict.fromkeys(ss))
    calls = [i for i in exe.instructions(r[0], r[1]) if i.mnemonic == "call"]
    out.write(f"\nfn {f:#x} ({r[1] - r[0]} B), {len(calls)} calls, reached from {len(callers)}: "
              f"{[hex(x) if x else (hex(p) if p else None) for _, x, p in callers[:5]]}\n")
    out.write("   texts: " + " | ".join(uniq[:14]) + "\n")
out.close()
