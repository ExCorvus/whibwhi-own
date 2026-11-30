import sys, re, struct, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s19_versions.txt", "w")
vals = {0x65F40FDD: "Apr2025 U2 (4061)", 0x65F41E9F: "Apr2026 U1 (7839)", 0x65F41EDD: "Apr2026 U5 (7901)",
        0x65F41807: "Oct2025 (6151)", 250402: "sdktype 250402", 260401: "sdktype 260401", 260405: "sdktype 260405",
        251000: "sdktype 251000", 0x0FDD0000 | 0x65F4: "swapped?", 26100: "26100 alone"}
for v, n in vals.items():
    pat = struct.pack("<I", v)
    hits = [m.start() for m in re.finditer(re.escape(pat), exe.data)]
    out.write(f"\n{n} = {v:#x}: {len(hits)} places\n")
    for h in hits[:25]:
        for name, va, vs, raw, rs in exe.sections:
            if raw <= h < raw + rs:
                rva = va + h - raw
                break
        else:
            out.write(f"   file {h:#x}\n"); continue
        line = f"   {name} {rva:#x}"
        if name == ".text":
            f = exe.function_of(rva)
            if f:
                ins = exe.instructions(f[0], f[1])
                for k, i in enumerate(ins):
                    if i.address <= rva < i.address + i.size:
                        nxt = [x for x in ins[k:k + 12] if x.mnemonic == "call"]
                        tgt = ""
                        if nxt:
                            c = nxt[0]; t = exe.rip_target(c)
                            im = exe.import_at(t) if t else None
                            tgt = f" -> next call {c.op_str}" + (f" = {im[0]}!{im[1]}" if im else "")
                        line += f" fn {f[0]:#x}: {i.mnemonic} {i.op_str}{tgt}"
                        break
        out.write(line + "\n")
out.close()
