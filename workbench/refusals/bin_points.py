# The data points the logs do not carry, read from the program file itself (read only): for every place a refusal
# returns to, the program's function around it, the texts that function names, what the program does right after
# the answer (the instructions around the return address), and who calls that function (two levels).
# Local tool in WORK, not in the repository. Its output stays in WORK (it holds instructions of the program).
import bisect, json, os, sys
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

WORK = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work"
OUT = WORK + r"\refusals\bin"
os.makedirs(OUT, exist_ok=True)
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
va, b = exe._code()
cand = np.nonzero((b[:-4] == 0xE8) | (b[:-4] == 0xE9))[0].astype(np.int64)
rel = (b[cand + 1].astype(np.int64) | (b[cand + 2].astype(np.int64) << 8) | (b[cand + 3].astype(np.int64) << 16)
       | (b[cand + 4].astype(np.int64) << 24))
rel = np.where(rel >= 1 << 31, rel - (1 << 32), rel)
dest = cand + va + 5 + rel

def callers_of(target):
    out = []
    for h in cand[dest == target].tolist():
        site = va + h
        try:
            ins = exe.at(site)
        except ValueError:
            continue
        if ins.mnemonic not in ("call", "jmp"):
            continue
        f = exe.function_of(site)
        if f:
            if any(i.address == site for i in exe.instructions(*f)):
                out.append((site, f[0], ins.mnemonic))
        else:
            piece = exe.stub_start(site)
            out.append((site, piece, ins.mnemonic + " (in a piece without .pdata)"))
    return out

def text_at(t):
    try:
        raw = exe.read(t, 160)
    except Exception:
        return None
    s = raw.split(b"\0")[0]
    if len(s) >= 4 and all(32 <= c < 127 for c in s):
        return s.decode()
    if len(raw) >= 8 and raw[1] == 0 and raw[3] == 0:
        w = raw.decode("utf-16-le", "ignore").split("\0")[0]
        if len(w) >= 4 and all(32 <= ord(c) < 127 for c in w):
            return "(wide) " + w
    return None

def texts_of(begin, end):
    out = []
    for ins in exe.instructions(begin, min(end, begin + 0x6000)):
        if ins.mnemonic in ("lea", "mov"):
            t = exe.rip_target(ins)
            if t is not None:
                s = text_at(t)
                if s and s not in out:
                    out.append(s[:100])
    return out

def window(addr, before=10, after=20):
    f = exe.function_of(addr)
    if not f:
        start = exe.stub_start(addr) or max(addr - 0x40, 0)
        ins = exe.instructions(start, addr + 0x80)
    else:
        ins = exe.instructions(f[0], f[1])
    idx = next((i for i, x in enumerate(ins) if x.address >= addr), None)
    if idx is None:
        return ["(the address is not at an instruction boundary of this function)"]
    lo, hi = max(idx - before, 0), min(idx + after, len(ins))
    return [("=> " if x.address == addr else "   ") + exe.text(x) for x in ins[lo:hi]]

cache = {}
def describe(addr, label, kind="return address (the call is the instruction before)"):
    lines = ["== %s: image+%#x, %s" % (label, addr, kind)]
    f = exe.function_of(addr)
    if f:
        lines.append("the program's function: %#x-%#x (%d bytes)" % (f[0], f[1], f[1] - f[0]))
        lines.append("texts it names: %s" % (texts_of(*f)[:14],))
    else:
        piece = exe.stub_start(addr)
        lines.append("no .pdata function; piece starts at %s" % (hex(piece) if piece else "?"))
        f = (piece, addr + 0x40) if piece else None
    lines.append("around the address:")
    lines.extend("  " + w for w in window(addr))
    if f and f[0]:
        lines.append("who calls this function (two levels):")
        for site, fn, how in callers_of(f[0])[:8]:
            fn_txt = []
            if fn:
                g = exe.function_of(fn)
                if g:
                    fn_txt = texts_of(*g)[:6]
            lines.append("  %s at %#x in fn %s  texts %s" % (how, site, hex(fn) if fn else "?", fn_txt))
            if fn:
                for s2, f2, h2 in callers_of(fn)[:5]:
                    t2 = []
                    if f2:
                        g2 = exe.function_of(f2)
                        if g2:
                            t2 = texts_of(*g2)[:4]
                    lines.append("    <- %s at %#x in fn %s  texts %s" % (h2, s2, hex(f2) if f2 else "?", t2))
    return lines

items = json.load(open(WORK + r"\refusals\items.json"))
targets = {}
for iid, rec in items["data"].items():
    for run, e in rec.items():
        for key in e["returns"]:
            if key.startswith("image+"):
                targets.setdefault(iid, set()).add(int(key[6:], 16))
for r, runs in items["pipe_returns"].items():
    pid = next(p for p, rr in items["pipe_items"] if rr == r)
    for run, e in runs.items():
        for key in e["returns"]:
            if key.startswith("image+"):
                targets.setdefault(pid, set()).add(int(key[6:], 16))
# imports whose log line carries no return address: every call site in the program file
sites = {
    "N1": [0x41d321d, 0x41d33f1, 0x41e3c82],            # getaddrinfo
    "N2": [0x55f6445],                                    # HCInitialize (through a stub)
    "N3": [0x28c734f, 0x41e2fe1, 0x41e66a6, 0x58aafab],  # socket (#23)
    "N4": [0x41e093b, 0x55e42de],                         # WinHttpOpen
    "VCVM": [0x1e1cfe0],                                  # D3D12ConfigureVirtualMemoryX (stub)
    "SFAC": [0x1d8e4f0],                                  # DStorageGetFactory (stub)
}
fault = {"FAULT": [0x13360a3]}
done = 0
for iid in sorted(set(targets) | set(sites) | set(fault)):
    lines = []
    for a in sorted(targets.get(iid, ())):
        lines += describe(a, iid)
        lines.append("")
    for s in sites.get(iid, ()):
        ins = exe.at(s)
        lines += describe(s + ins.size, iid, "after the call site %#x (one of the program's sites of this import; the log does not say which one ran)" % s)
        lines.append("")
    for s in fault.get(iid, ()):
        lines += describe(s, iid, "the faulting instruction itself")
        lines.append("")
    with open(os.path.join(OUT, iid + ".txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    done += 1
    print(iid, len(targets.get(iid, ())) + len(sites.get(iid, ())) + len(fault.get(iid, ())), flush=True)
print("files:", done)
