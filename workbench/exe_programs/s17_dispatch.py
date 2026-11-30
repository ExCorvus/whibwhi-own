import sys, re, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s17_dispatch.txt", "w")
cands = [0x54ea1a0, 0x5cc3120, 0x61d090, 0x1055e90, 0x4e80070, 0x1e34880, 0x45e4960, 0x3c2b800, 0x137e80, 0x138040,
         0x1388b0, 0x5c69f0, 0x4082060, 0x5b4c5b0, 0x3eec860]
for f in cands:
    r = exe.function_of(f)
    ins = exe.instructions(r[0], r[1])
    idx = {i.address: k for k, i in enumerate(ins)}
    jumps = [k for k, i in enumerate(ins) if i.mnemonic == "jmp" and not i.op_str.startswith("0x") and "[" not in i.op_str]
    for k in jumps:
        # find instructions within 16 back that load a byte/word from memory (the opcode fetch)
        fetch = None
        for j in range(k - 1, max(0, k - 16), -1):
            i = ins[j]
            if i.mnemonic in ("movzx", "movsx") and ("byte ptr" in i.op_str or "word ptr" in i.op_str) and "rip" not in i.op_str:
                fetch = f"{i.address:#x} {i.mnemonic} {i.op_str}"
                break
        # how many direct jumps in the function go back to the block holding this dispatch (within 40 bytes before)
        start = ins[max(0, k - 16)].address
        back = sum(1 for i in ins if i.mnemonic.startswith("j") and i.op_str.startswith("0x") and start <= int(i.op_str, 16) <= ins[k].address and i.address > ins[k].address)
        out.write(f"fn {f:#x} ({r[1] - r[0]} B) jmp {ins[k].address:#x}: fetch {fetch}; jumps back to the dispatch {back}\n")
out.close()
