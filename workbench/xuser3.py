import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser3.txt", "w")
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
    # argument regs read before first use (rcx..r9, and stack args)
    out.write(f"\nthunk {b:#x} method +{slot}\n")
    for c in exe.callers(b)[:3]:
        prev = list(exe.instructions(max(0, c - 0x30), c + 5))
        sets = [f"{p.mnemonic} {p.op_str}" for p in prev if re.match(r"(e|r)?(cx|dx|8d?|9d?|cl|dl)\b|r8|r9", p.op_str.split(",")[0].strip()) and p.address < c]
        out.write(f"  caller {c:#x}: {sets[-5:]}\n")
out.close()
