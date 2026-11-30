import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_ifaces.txt", "w")
def guids(b, e):
    res = []
    for i in exe.instructions(b, e):
        if i.mnemonic == "lea" and "rip" in i.op_str:
            r = exe.rip_target(i)
            if r: res.append(r)
    return res
seen_pairs = {}
for site, fn, ins in exe.rip_references(0x5f41110):
    b, e = exe.function_of(site)
    ii = list(exe.instructions(b, e))
    q = [i for i in ii if i.mnemonic == "call" and i.op_str == "0x55de048"]
    if not q:
        out.write(f"thunk {b:#x}: no query call (!)\n"); continue
    # find the two lea immediately before the query call
    k = ii.index(q[0])
    rs = [exe.rip_target(ii[j]) for j in range(max(0, k-4), k) if ii[j].mnemonic == "lea" and "rip" in ii[j].op_str]
    rs = [r for r in rs if r]
    slot = None
    for j in range(k, min(len(ii), k + 12)):
        m = re.match(r"rax, qword ptr \[rax \+ (0x[0-9a-f]+)\]", ii[j].op_str)
        if ii[j].mnemonic == "mov" and m:
            slot = m.group(1); break
    out.write(f"thunk {b:#x}: query with {[hex(r) for r in rs]} method +{slot}\n")
    key = tuple(rs)
    seen_pairs.setdefault(key, []).append((b, slot))
out.write("\nby interface pair:\n")
for key, v in seen_pairs.items():
    out.write(f"  {[hex(r) for r in key]}: {[(hex(b), s) for b, s in v]}\n")
out.close()
