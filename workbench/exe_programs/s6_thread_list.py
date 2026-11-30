import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s6_thread_list.txt", "w")
TEXT = exe.section(".text")
RD = exe.section(".rdata")
DA = exe.section(".data")
def in_sec(s, a):
    return s[1] <= a < s[1] + s[2]

def describe(a):
    if in_sec(TEXT, a):
        f = exe.function_of(a)
        return f"code {a:#x}" + ("" if f and f[0] == a else " (inside)" if f else " (no pdata)")
    if in_sec(RD, a):
        s = exe.cstring(a, 80)
        if len(s) >= 3 and all(32 <= ord(c) < 127 for c in s):
            return f"text '{s}'"
        return f"rdata {a:#x}"
    if in_sec(DA, a):
        return f"data {a:#x}"
    return f"{a:#x}"

for f in (0x1ad0ef0, 0x1ad0fd0, 0x55e85a0):
    b, e = exe.function_of(f)
    out.write(f"\n=== fn {b:#x} ({e - b} B)\n")
    for i in exe.instructions(b, e):
        if i.mnemonic == "call" or exe.rip_target(i) is not None:
            out.write("   " + exe.text(i) + "\n")

out.write("\n=== thread starts: callers of fn 0x1ad0ef0 / 0x1ad0fd0\n")
seen = 0
for target in (0x1ad0ef0, 0x1ad0fd0):
    for site, fn, piece in exe.reached_by(target, 1):
        start = fn or piece
        if start is None:
            out.write(f" site {site:#x}: no function\n")
            continue
        f = exe.function_of(site)
        body = exe.instructions(f[0], f[1]) if f else exe.instructions(piece, site + 5)
        args = []
        for i in body:
            if site - 0x80 <= i.address < site:
                t = exe.rip_target(i)
                if t is not None and i.mnemonic == "lea":
                    args.append(f"{i.op_str.split(',')[0]}={describe(t)}")
                if i.mnemonic == "mov" and i.op_str.split(",")[0].strip() in ("ecx", "edx", "r8d", "r9d", "dword ptr [rsp + 0x20]", "dword ptr [rsp + 0x28]", "dword ptr [rsp + 0x30]") and i.op_str.split(",")[1].strip().startswith("0x"):
                    args.append(f"{i.op_str}")
        out.write(f" -> {target:#x} from {site:#x} in {start:#x}: {'; '.join(args[-8:])}\n")
        seen += 1
out.write(f"\n{seen} sites\n")
out.close()
