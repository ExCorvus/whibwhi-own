from lib import *
e = exe()
def full(a, t, lim=120):
    f = e.function_of(a)
    rb = [(hex(x), hex(y) if y else None, hex(z) if z else None) for x, y, z in e.reached_by(a, 1)][:8]
    print(f"== {t} {a:#x} {tuple(hex(x) for x in f) if f else None} reached by {rb}")
    for l in compact(a, f[1] if f else a + 0x60, every=True, limit=lim):
        if not l.endswith("int3 "):
            print("  " + l)
full(0x1f67650, "writes +0x661")
full(0x5bb5390, "reads +0x660, asks add user")
full(0x3db7d0, "table user", 60)
# who calls the table's vtable slot 3 (update)?: look for 'call qword ptr [rax + 0x18]' right after 'mov rax, [rip+table]'
for s, f, i in e.rip_references(0x9ab3020):
    ff = e.function_of(s)
    seq = e.instructions(s, min(ff[1], s + 0x20), limit=4)
    print("  ref", hex(s), "in", hex(f), " | ".join(f"{x.mnemonic} {x.op_str}" for x in seq))
