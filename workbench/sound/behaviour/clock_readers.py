# For each function that reads the program's audio clock (0xaa31c34 ms, 0xaa31c38 delta seconds, 0xaa31c3c beat
# count copy): its callers, the texts it and its direct callees name, imports reached (depth 3). Read-only.
import collections
from rd import exe, text_at, import_slots
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

def bounds(f):
    b = exe.function_of(f)
    return b if b else (f, f + 0x100)

def info(f):
    b, e = bounds(f)
    texts, calls, imps = [], [], []
    for i in exe.instructions(b, min(e, b + 0x4000)):
        t = exe.rip_target(i)
        if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X86_OP_IMM:
            calls.append(i.operands[0].imm)
        if t is not None:
            imp = import_slots().get(t)
            if imp:
                imps.append(imp[1])
            elif i.mnemonic == "lea":
                x = text_at(t)
                if x:
                    texts.append(x[:50])
    return texts, calls, imps

o = open("clock_readers.txt", "w", encoding="utf-8")
for g, name in ((0xaa31c34, "audio clock in ms"), (0xaa31c38, "audio delta in seconds"), (0xaa31c3c, "beat count copy")):
    o.write(f"== readers of {g:#x} ({name})\n")
    for a, f, ins in exe.rip_references(g):
        if f == 0x25a57b0:
            continue
        texts, calls, imps = info(f)
        sub_texts = []
        for c in calls[:40]:
            t2, _, i2 = info(c)
            sub_texts += t2
            imps += i2
        callers = [hex(x[1] or x[2] or 0) for x in exe.reached_by(f, 1)][:6]
        o.write(f"  fn {f:#x} at {a:#x} ({ins.mnemonic}); callers {callers}\n")
        if texts:
            o.write(f"     texts: {texts[:8]}\n")
        if sub_texts:
            o.write(f"     callees' texts: {sorted(set(sub_texts))[:10]}\n")
        if imps:
            o.write(f"     imports: {sorted(set(imps))[:10]}\n")
o.close()
print("ok")
