from oslib import *
e = exe()
def up(a, depth=0, seen=None, maxd=6, fh=None):
    seen = seen if seen is not None else set()
    if a in seen or depth > maxd:
        return
    seen.add(a)
    rb = e.reached_by(a, 2)
    pr = ptr_refs([a])[a]
    f = e.function_of(a)
    s = "  " * depth + f"fn {a:#x} ({(f[1]-f[0]) if f else '?'} B): callers " + ", ".join(sorted(set((hex(y) if y else f"piece {z:#x}" if z else "?") for x, y, z in rb))) + (" | ptrs " + ", ".join(f"{n}:{r:#x}" for n, r in pr) if pr else "")
    fh.write(s + "\n")
    callers = sorted(set(y for x, y, z in rb if y))
    if len(callers) > 6:
        fh.write("  " * depth + f"   ({len(callers)} callers: not followed)\n")
        return
    for c in callers:
        up(c, depth + 1, seen, maxd, fh)
with open(OUT + r"\up_1330560.txt", "w") as fh:
    up(0x1330560, fh=fh)
print(open(OUT + r"\up_1330560.txt").read()[:3500])
print(open(OUT + r"\fn_01330560.txt").read())
