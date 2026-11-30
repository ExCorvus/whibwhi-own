# Does the frame pacer (fn 0x1e0fb30) reach, by direct calls (depth 6), any function that reads the sound engine's
# pointer, the sound area slot, the output object fields; and do the engine readers name the timing table 0x75de4b0?
# Read-only. Writes reach_check.txt.
from rd import exe
from capstone.x86 import X86_OP_IMM

def calls_of(f):
    fb = exe.function_of(f)
    if not fb:
        return []
    out = []
    for i in exe.instructions(fb[0], fb[1]):
        if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X86_OP_IMM:
            t = i.operands[0].imm
            if not (fb[0] <= t < fb[1]):
                out.append(t)
    return out

def reach(root, depth):
    seen = {root}
    frontier = [root]
    for _ in range(depth):
        nxt = []
        for g in frontier:
            for c in calls_of(g):
                fc = exe.function_of(c)
                c0 = fc[0] if fc else c
                if c0 not in seen:
                    seen.add(c0); nxt.append(c0)
        frontier = nxt
        if len(seen) > 4000:
            break
    return seen

eng = {f for a, f, i in exe.rip_references(0xa924088)}
table = {f for a, f, i in exe.rip_references(0x75de4b0)}
o = open("reach_check.txt", "w", encoding="utf-8")
o.write(f"functions naming the sound engine pointer: {len(eng)}; naming the timing table 0x75de4b0: {len(table)}\n")
o.write(f"both: {[hex(x) for x in sorted(eng & table)]}\n")
for root in (0x1e0fb30,):
    r = reach(root, 6)
    o.write(f"fn {root:#x} reaches {len(r)} functions (direct calls, depth 6); of them name the sound engine: "
            f"{[hex(x) for x in sorted(r & eng)]}\n")
o.write(f"timing table users: {[hex(x) for x in sorted(table)]}\n")
o.close()
print("ok")
