# Read-only: the direct-call path from a road function to a target, and the instructions before each call into the
# target (to see which handle / global goes in). Usage: python paths.py root target [root target ...]
import os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, "..")
from rd import exe, note
from capstone.x86 import X86_OP_IMM

def bounds(f):
    b = exe.function_of(f)
    return b if b else (f, f + 0x80)

def calls(f):
    b, e = bounds(f)
    out = []
    for i in exe.instructions(b, min(e, b + 0x6000)):
        if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X86_OP_IMM:
            t = i.operands[0].imm
            if not (b <= t < e):
                fc = exe.function_of(t)
                out.append(((fc[0] if fc else t), i.address))
    return out

o = open("paths.txt", "a", encoding="utf-8")
args = [int(x, 16) for x in sys.argv[1:]]
for root, target in zip(args[::2], args[1::2]):
    parent = {root: None}
    frontier = [root]
    found = None
    for _ in range(7):
        nxt = []
        for g in frontier:
            for c, site in calls(g):
                if c not in parent:
                    parent[c] = (g, site)
                    if c == target:
                        found = c
                    nxt.append(c)
        frontier = nxt
        if found:
            break
    o.write(f"== {root:#x} -> {target:#x}\n")
    if not found:
        o.write("   not reached\n")
        continue
    chain = []
    c = target
    while parent[c]:
        g, site = parent[c]
        chain.append((g, site, c))
        c = g
    for g, site, c in reversed(chain):
        o.write(f"   fn {g:#x} calls {c:#x} at {site:#x}\n")
        ins = exe.instructions(max(bounds(g)[0], site - 0x30), site + 1)
        k = [i for i in ins if i.address <= site][-6:]
        for i in k:
            o.write(f"        {i.address:#x} {i.mnemonic} {i.op_str}{note(i)}\n")
o.close()
print("ok")
