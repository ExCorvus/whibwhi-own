import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser2.txt", "w")
refs = exe.rip_references(0x5f41110)
out.write(f"{len(refs)} thunks\n")
for site, fn, ins in refs:
    b, e = exe.function_of(site)
    calls = [i for i in exe.instructions(b, e) if i.mnemonic in ("call", "jmp") and "[r" in i.op_str and "+" in i.op_str]
    slots = [re.search(r"\+ (0x[0-9a-f]+)\]", i.op_str).group(1) for i in calls if re.search(r"\+ (0x[0-9a-f]+)\]", i.op_str)]
    callers = exe.callers(b)
    cs = []
    for c in callers[:6]:
        prev = list(exe.instructions(max(0, c - 0x20), c))
        imm = [f"{p.mnemonic} {p.op_str}" for p in prev if p.op_str.startswith(("ecx,", "cl,")) ]
        cs.append(f"{c:#x}{(' ' + imm[-1]) if imm else ''}")
    out.write(f"thunk {b:#x} ({e-b} B) slots {slots} callers {len(callers)}: {cs}\n")
out.close()
