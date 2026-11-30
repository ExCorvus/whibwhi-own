import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
im = Image(EXE)

def strat(t):
    try:
        for n, va, vs, raw, rs in im.sections:
            if va <= t < va + vs and n not in (".text",):
                s = im.cstring(t, 120)
                if len(s) >= 3 and all(32 <= ord(c) < 127 for c in s):
                    return repr(s)
                # wide?
                raw_ = im.read(t, 120)
                if raw_[1:2] == b"\0" and raw_[0:1] != b"\0":
                    w = raw_.decode("utf-16le", "replace").split("\0")[0]
                    if len(w) >= 3:
                        return "L" + repr(w)
    except Exception:
        pass
    return None

def dump(begin, end=None, out=None):
    f = im.function_of(begin)
    if end is None and f:
        begin2, end2 = f
        if begin == begin2:
            end = end2
    lines = []
    for ins in im.instructions(begin, end):
        line = im.text(ins)
        t = im.rip_target(ins)
        if t is not None:
            s = strat(t)
            if s:
                line += "  " + s
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tgt = int(ins.op_str, 16)
            ff = im.function_of(tgt)
            line += f"  -> fn {ff[0]:#x}" if ff else "  -> (no pdata)"
        lines.append(line)
    txt = "\n".join(lines)
    if out:
        open(out, "w").write(txt)
    return txt

def fn(a):
    f = im.function_of(a)
    return f
