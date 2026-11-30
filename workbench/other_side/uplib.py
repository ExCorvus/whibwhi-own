from oslib import *
import sys
e = exe()
def up(a, depth, seen, maxd, fh, maxcallers=5):
    if a in seen or depth > maxd:
        return
    seen.add(a)
    rb = e.reached_by(a, 2)
    pr = ptr_refs([a])[a]
    f = e.function_of(a)
    callers = sorted(set(y for x, y, z in rb if y))
    s = "  " * depth + f"fn {a:#x} ({(f[1]-f[0]) if f else '?'} B): callers " + ", ".join(hex(c) for c in callers[:12]) + (" ..." if len(callers) > 12 else "") + (" | ptrs " + ", ".join(f"{n}:{r:#x}" for n, r in pr[:4]) if pr else "")
    fh.write(s + "\n")
    if len(callers) > maxcallers:
        fh.write("  " * depth + f"   ({len(callers)} callers: not followed)\n")
        return
    for c in callers:
        up(c, depth + 1, seen, maxd, fh, maxcallers)
if __name__ == "__main__":
    maxd = int(sys.argv[1])
    for x in sys.argv[2:]:
        a = int(x, 16)
        name = OUT + f"\\up_{a:x}.txt"
        with open(name, "w") as fh:
            up(a, 0, set(), maxd, fh)
        print(open(name).read()[:2500])
