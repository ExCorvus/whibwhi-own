import sys, struct, os
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\other_side"
_exe = None

def exe():
    global _exe
    if _exe is None:
        _exe = Image(EXE)
    return _exe

def secname(rva):
    for name, va, vsize, raw, rawsize in exe().sections:
        if va <= rva < va + vsize:
            return name
    return None

def text_at(rva):
    try:
        raw = exe().read(rva, 96)
    except Exception:
        return None
    n = raw.find(b"\0")
    if n >= 4 and all(32 <= c < 127 for c in raw[:n]):
        return raw[:n].decode("ascii")
    # wide
    w = raw[:96]
    s = ""
    for i in range(0, 94, 2):
        c = w[i] | (w[i + 1] << 8)
        if c == 0:
            break
        if not (32 <= c < 127):
            return None
        s += chr(c)
    return ("L:" + s) if len(s) >= 4 else None

def whole(start):
    """all pdata pieces that belong to function start (primary) - only contiguous one used"""
    e = exe()
    f = e.function_of(start)
    return f

def dump(rva, name=None, maxprint=0):
    e = exe()
    f = e.function_of(rva)
    if not f:
        print(f"{rva:#x}: not in a function")
        return None
    b, en = f
    path = os.path.join(OUT, name or f"fn_{b:08x}.txt")
    lines = []
    calls = []
    for ins in e.instructions(b, en):
        t = e.rip_target(ins)
        line = e.text(ins)
        if t is not None:
            sn = secname(t)
            if sn and sn != ".text":
                s = text_at(t)
                if s:
                    line += f'  "{s}"'
                imp = e.import_at(t)
                if imp:
                    line += f"  IMPORT {imp[0]}!{imp[1]}"
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tgt = int(ins.op_str, 16)
            if not (b <= tgt < en):
                calls.append((ins.address, ins.mnemonic, tgt))
        elif ins.mnemonic == "call":
            calls.append((ins.address, "icall", ins.op_str))
        lines.append(line)
    with open(path, "w") as fh:
        fh.write(f"function {b:#x}..{en:#x} ({en-b} bytes)\n")
        fh.write("\n".join(lines))
    print(f"fn {b:#x}..{en:#x} ({en-b} B, {len(lines)} ins) -> {os.path.basename(path)}")
    for l in lines[:maxprint]:
        print("  " + l)
    return b, en, lines, calls

def ptr_refs(rvas):
    """find 8-byte pointers to image_base+rva in the raw file; returns {rva: [rva of the pointer]}"""
    e = exe()
    import numpy as np
    out = {r: [] for r in rvas}
    d = e.data
    for r in rvas:
        pat = struct.pack("<Q", e.image_base + r)
        pos = d.find(pat)
        while pos != -1:
            for name, va, vsize, raw, rawsize in e.sections:
                if raw <= pos < raw + rawsize:
                    out[r].append((name, va + pos - raw))
            pos = d.find(pat, pos + 1)
    return out
