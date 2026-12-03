import sys, re, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s15_switches.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
# indirect jmp through a register: FF E0-E7 or 41 FF E0-E7
hits = [m.start() + tva for m in re.finditer(rb"(?:\x41)?\xff[\xe0-\xe7]", text)]
byf = collections.defaultdict(list)
for a in hits:
    f = exe.function_of(a)
    if f:
        byf[f].append(a)
out.write(f"indirect register jumps (byte hits) in {len(byf)} functions\n")
res = []
for f, sites in byf.items():
    ins = exe.instructions(f[0], f[1])
    addr = {i.address: k for k, i in enumerate(ins)}
    for s in sites:
        k = addr.get(s)
        if k is None or not ins[k].mnemonic == "jmp":
            continue
        # look back up to 14 instructions for: lea table (rip), cmp bound
        bound = None; table = None
        for j in range(k - 1, max(0, k - 14), -1):
            i = ins[j]
            t = exe.rip_target(i)
            if i.mnemonic == "lea" and t is not None and table is None:
                table = t
            if i.mnemonic == "cmp" and bound is None:
                try:
                    bound = int(i.op_str.split(",")[1], 0)
                except Exception:
                    pass
        if bound is not None and table is not None:
            res.append((bound + 1, f[0], f[1] - f[0], s, table))
res.sort(reverse=True)
out.write("largest switches: cases, function, function size, jump site, table\n")
for r in res[:60]:
    out.write(f"  {r[0]:5}  fn {r[1]:#x} ({r[2]} B)  jmp {r[3]:#x}  table {r[4]:#x}\n")
out.close()
