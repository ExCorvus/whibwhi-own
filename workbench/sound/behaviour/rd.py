# Reading helper for the sound behaviour reading (WORK only, read-only on the program file).
# Usage: python rd.py <out.txt> cmd arg [cmd arg ...]
#   list:FN        annotated listing of the function holding FN
#   range:A-B      annotated listing A..B
#   callers:T      reached_by(T) (direct calls/jumps, also through small pieces)
#   refs:T         rip-relative references to T (with function)
#   imp:NAME       import slots whose function name contains NAME, and who calls them (through stubs too)
import sys, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
exe = Image(EXE)

_imports = None


def import_slots():
    global _imports
    if _imports is None:
        _imports = {}
        pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
        rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
        while rva:
            lookup, _t, _c, name, address = struct.unpack("<IIIII", exe.read(rva, 20))
            if name == 0:
                break
            lib = exe.cstring(name)
            entry, i = lookup or address, 0
            while True:
                v = struct.unpack("<Q", exe.read(entry + 8 * i, 8))[0]
                if not v:
                    break
                fn = f"#{v & 0xFFFF}" if v >> 63 else exe.cstring((v & 0x7FFFFFFF) + 2)
                _imports[address + 8 * i] = (lib, fn)
                i += 1
            rva += 20
    return _imports


def text_at(t):
    try:
        b = exe.read(t, 96)
    except Exception:
        return None
    s = b.split(b"\0")[0]
    if len(s) >= 4 and all(32 <= c < 127 for c in s):
        return s.decode()
    if len(b) >= 8 and b[1] == 0 and b[3] == 0:
        w = b.decode("utf-16-le", "ignore").split("\0")[0]
        if len(w) >= 4 and all(32 <= ord(c) < 127 for c in w):
            return "W:" + w
    return None


def stub_target(t):
    """If t is a 'jmp [rip+x]' import stub, the import."""
    try:
        i = exe.at(t)
    except Exception:
        return None
    if i.mnemonic == "jmp":
        r = exe.rip_target(i)
        if r is not None:
            return import_slots().get(r)
    return None


def note(i):
    t = exe.rip_target(i)
    parts = []
    if t is not None:
        imp = import_slots().get(t)
        if imp:
            parts.append(f"import {imp[0]}!{imp[1]}")
        else:
            parts.append(f"{t:#x}")
            x = text_at(t)
            if x:
                parts.append(f"text {x[:70]!r}")
            elif i.mnemonic in ("movss", "vmovss", "mulss", "vmulss", "divss", "vdivss", "addss", "vaddss", "comiss",
                                "vcomiss", "ucomiss", "vucomiss", "subss", "vsubss", "cvtss2sd", "vcvtss2sd",
                                "vbroadcastss", "vmaxss", "vminss"):
                parts.append(f"float {exe.float32(t)!r}")
            elif i.mnemonic in ("movsd", "vmovsd", "mulsd", "vmulsd", "divsd", "vdivsd", "addsd", "vaddsd",
                                "comisd", "vcomisd", "ucomisd", "vucomisd", "subsd", "vsubsd"):
                parts.append(f"double {struct.unpack('<d', exe.read(t, 8))[0]!r}")
    if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X86_OP_IMM:
        s = stub_target(i.operands[0].imm)
        if s:
            parts.append(f"-> {s[0]}!{s[1]}")
    return ("  ; " + " ".join(parts)) if parts else ""


def listing(b, e, out):
    for i in exe.instructions(b, e):
        out.write(f"  {i.address:8x}  {i.mnemonic:8} {i.op_str}{note(i)}\n")


def fn_bounds(a):
    f = exe.function_of(a)
    return f if f else (a, a + 0x200)


def full_function(a):
    """all .pdata ranges that chain to the same primary function"""
    f = exe.function_of(a)
    if not f:
        return [(a, a + 0x200)]
    return [f]


def run(out, cmd, arg):
    if cmd == "list":
        a = int(arg, 16)
        b, e = fn_bounds(a)
        out.write(f"== fn {b:#x}-{e:#x} ({e - b} B)\n")
        listing(b, e, out)
    elif cmd == "range":
        a, z = (int(x, 16) for x in arg.split("-"))
        out.write(f"== range {a:#x}-{z:#x}\n")
        listing(a, z, out)
    elif cmd == "callers":
        t = int(arg, 16)
        out.write(f"== reached_by {t:#x}\n")
        for c in exe.reached_by(t, 3):
            out.write(f"  {tuple(hex(x) if isinstance(x, int) else x for x in c)}\n")
    elif cmd == "refs":
        t = int(arg, 16)
        out.write(f"== rip refs {t:#x}\n")
        for a, f, i in exe.rip_references(t):
            out.write(f"  {a:8x} fn {f:#x}  {i.mnemonic} {i.op_str}\n")
    elif cmd == "imp":
        out.write(f"== imports containing {arg!r}\n")
        for slot, (lib, fn) in sorted(import_slots().items()):
            if arg.lower() in fn.lower() or arg.lower() in lib.lower():
                out.write(f" slot {slot:#x} {lib}!{fn}\n")
                for a, f, i in exe.rip_references(slot):
                    out.write(f"    used at {a:8x} fn {f:#x} {i.mnemonic}\n")
                    if i.mnemonic == "jmp":
                        for c in exe.reached_by(a, 1):
                            out.write(f"      stub reached {tuple(hex(x) if isinstance(x, int) else x for x in c)}\n")
                # stubs without pdata: byte scan for ff 25
                va, bb = exe._code()
                import numpy as np
                d = (bb[2:-3].astype(np.int64) | (bb[3:-2].astype(np.int64) << 8) | (bb[4:-1].astype(np.int64) << 16)
                     | (bb[5:].astype(np.int64) << 24))
                d = np.where(d >= 1 << 31, d - (1 << 32), d)
                pos = np.arange(len(d), dtype=np.int64) + va
                hits = np.nonzero((bb[:-5] == 0xFF) & (bb[1:-4] == 0x25) & (pos + 6 + d == slot))[0]
                for h in hits.tolist():
                    s = va + h
                    out.write(f"    stub jmp at {s:#x}\n")
                    for c in exe.reached_by(s, 1):
                        out.write(f"      reached {tuple(hex(x) if isinstance(x, int) else x for x in c)}\n")
                hits = np.nonzero((bb[:-5] == 0xFF) & (bb[1:-4] == 0x15) & (pos + 6 + d == slot))[0]
                for h in hits.tolist():
                    s = va + h
                    f = exe.function_of(s)
                    out.write(f"    call [slot] at {s:#x} fn {f[0] if f else 0:#x}\n")


if __name__ == "__main__":
    path = sys.argv[1]
    with open(path, "w", encoding="utf-8") as out:
        for a in sys.argv[2:]:
            cmd, arg = a.split(":", 1)
            run(out, cmd, arg)
            out.write("\n")
    print("ok", path)
