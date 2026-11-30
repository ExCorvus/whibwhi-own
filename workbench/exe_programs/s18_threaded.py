import sys, re, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s18_threaded.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
hits = [m.start() + tva for m in re.finditer(rb"(?:\x41)?\xff[\xe0-\xe7]|\xff\x24[\x80-\xff]|\x41\xff\x24", text)]
byf = collections.Counter()
for a in hits:
    f = exe.function_of(a)
    if f:
        byf[f] += 1
rows = []
for f, n in byf.most_common(400):
    if n < 8:
        break
    ins = exe.instructions(f[0], f[1])
    ij = [i for i in ins if i.mnemonic == "jmp" and not i.op_str.startswith("0x")]
    if len(ij) < 8:
        continue
    # table: lea rip just before each jmp
    tabs = collections.Counter()
    fetch = 0
    for k, i in enumerate(ins):
        if i in ij:
            pass
    pos = {i.address: k for k, i in enumerate(ins)}
    for i in ij:
        k = pos[i.address]
        for j in range(k - 1, max(0, k - 10), -1):
            t = exe.rip_target(ins[j])
            if ins[j].mnemonic == "lea" and t is not None:
                tabs[t] += 1
                break
        for j in range(k - 1, max(0, k - 10), -1):
            if ins[j].mnemonic in ("movzx", "movsx") and "byte ptr" in ins[j].op_str:
                fetch += 1
                break
    top = tabs.most_common(1)[0] if tabs else (0, 0)
    rows.append((len(ij), f[0], f[1] - f[0], top[1], top[0], fetch))
rows.sort(reverse=True)
out.write("indirect jumps, function, size, jumps sharing the most common table, that table, jumps right after a byte read\n")
for r in rows[:40]:
    out.write(f"  {r[0]:4}  fn {r[1]:#x} ({r[2]} B)  same table {r[3]:4} ({r[4]:#x})  byte-read {r[5]}\n")
out.close()
