# Who reads the sound engine's global pointer (0xa924088), and which of them then read the beat count (+0x1548),
# the summed number (+0x1550) or other engine fields. Read-only. Writes engine_readers.txt.
import collections
from rd import exe
from capstone.x86 import X86_OP_MEM, X86_REG_RIP, X86_OP_REG

G = 0xa924088
refs = exe.rip_references(G)
funcs = collections.OrderedDict()
for a, f, ins in refs:
    funcs.setdefault(f, []).append(a)

out = open("engine_readers.txt", "w", encoding="utf-8")
out.write(f"instructions naming the sound engine pointer {G:#x}: {len(refs)} in {len(funcs)} functions\n\n")
interesting = (0x1548, 0x1550, 0x1555, 0x1554, 0x3cdf8, 0x3cdf9, 0x3cdfa, 0x3cdfd)
for f, sites in funcs.items():
    fb = exe.function_of(f)
    ins_all = exe.instructions(fb[0], fb[1]) if fb else []
    hits = []
    for s in sites:
        # register loaded from G at s
        idx = next((k for k, i in enumerate(ins_all) if i.address == s), None)
        if idx is None:
            continue
        i0 = ins_all[idx]
        if i0.mnemonic != "mov" or i0.operands[0].type != X86_OP_REG:
            continue
        reg = i0.operands[0].reg
        for j in ins_all[idx + 1: idx + 12]:
            for op in j.operands:
                if op.type == X86_OP_MEM and op.mem.base == reg and op.mem.disp in interesting:
                    hits.append(f"{j.address:#x} {j.mnemonic} {j.op_str}")
    out.write(f"fn {f:#x}: {len(sites)} uses" + (f"; reads after load: {hits}" if hits else "") + "\n")
out.close()
print("ok")
