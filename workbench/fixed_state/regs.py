import re, sys, pickle, os
chip = r"E:\third_party\amd-pal\src\core\hw\gfxip\gfx9\chip"
cache = r"C:\Users\<user>\AppData\Local\Temp\opencode\fixed_state\fields.pkl"
def load():
    if os.path.exists(cache):
        return pickle.load(open(cache, "rb"))
    shifts, masks = {}, {}
    rx = re.compile(r"constexpr unsigned int\s+(\w+?)__(\w+?)_{1,2}(SHIFT|MASK)\s*=\s*(0x[0-9a-fA-F]+)")
    for name, d in (("gfx9_plus_merged_shift.h", shifts), ("gfx9_plus_merged_mask.h", masks)):
        for line in open(os.path.join(chip, name), errors="replace"):
            m = rx.match(line)
            if m:
                d[(m.group(1), m.group(2))] = int(m.group(4), 16)
    regs = {}
    for (reg, field), sh in shifts.items():
        mk = masks.get((reg, field))
        if mk is not None:
            regs.setdefault(reg, []).append((sh, mk, field))
    for r in regs: regs[r].sort()
    pickle.dump(regs, open(cache, "wb"))
    return regs
regs = load()
def decode(reg, value):
    out = []; covered = 0
    for sh, mk, field in regs.get(reg, []):
        covered |= mk
        v = (value & mk) >> sh
        if v: out.append(f"{field}={v:#x}")
    rest = value & ~covered & 0xffffffff
    return ", ".join(out) + (f"  [bits outside the fields: {rest:#x}]" if rest else "")
if __name__ == "__main__":
    args = sys.argv[1:]
    if args and args[0] == "find":
        for r in sorted(regs):
            if re.search(args[1], r): print(r, len(regs[r]))
    else:
        for i in range(0, len(args), 2):
            print(f"{args[i]} {args[i+1]}: {decode(args[i], int(args[i+1], 16))}")


