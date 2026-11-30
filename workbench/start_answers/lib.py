"""Shared helpers for the start-answers reading (read-only; prints to stdout, writes nothing of the exe)."""
import sys, string
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
_exe = None
_imports = None


def exe():
    global _exe
    if _exe is None:
        _exe = Image(EXE)
    return _exe


def slots():
    """import slot rva -> 'library!function'"""
    global _imports
    if _imports is None:
        import struct
        e = exe()
        d = e.data
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        rva = struct.unpack_from("<I", d, pe + 24 + 112 + 8)[0]
        _imports = {}
        while rva:
            lookup, _t, _c, name, address = struct.unpack("<IIIII", e.read(rva, 20))
            if name == 0:
                break
            entry, i = lookup or address, 0
            while True:
                v = struct.unpack("<Q", e.read(entry + 8 * i, 8))[0]
                if not v:
                    break
                fn = f"#{v & 0xFFFF}" if v >> 63 else e.cstring((v & 0x7FFFFFFF) + 2)
                _imports[address + 8 * i] = e.cstring(name).split("-l1")[0].replace("api-ms-win-", "") + "!" + fn
                i += 1
            rva += 20
    return _imports


def text_at(rva, n=80):
    e = exe()
    try:
        raw = e.read(rva, n)
    except ValueError:
        return None
    s = raw.split(b"\0")[0]
    if len(s) >= 3 and all(32 <= c < 127 for c in s):
        return s.decode()
    # utf-16
    try:
        w = raw.decode("utf-16-le", "ignore").split("\0")[0]
        if len(w) >= 3 and all(32 <= ord(c) < 127 for c in w):
            return "u'" + w
    except Exception:
        pass
    return None


def compact(begin, end=None, limit=None, every=False):
    """Calls, rip references (with texts), compares with numbers, conditional jumps, returns."""
    e = exe()
    out = []
    for ins in e.instructions(begin, end, limit=limit):
        m = ins.mnemonic
        t = e.rip_target(ins)
        keep = every or m in ("call", "ret", "int3") or m.startswith("j") and m != "jmp" or m == "jmp" \
            or t is not None or (m in ("cmp", "test") and "0x" in ins.op_str) \
            or (m == "mov" and ("edx, 0x" in ins.op_str or "ecx, 0x" in ins.op_str or "r8d, 0x" in ins.op_str
                                or "r9d, 0x" in ins.op_str))
        if not keep:
            continue
        line = f"{ins.address:#x} {m} {ins.op_str}"
        if m in ("call", "jmp") and ins.op_str.startswith("0x"):
            try:
                tgt = int(ins.op_str, 16)
                first = e.instructions(tgt, tgt + 16, limit=1)
                if first and first[0].mnemonic == "jmp":
                    st = e.rip_target(first[0])
                    if st in slots():
                        line += f"  ; stub [{slots()[st]}]"
            except Exception:
                pass
        if t is not None:
            imp = slots().get(t)
            s = None if imp else text_at(t)
            line += f"  ; {t:#x}" + (f" [{imp}]" if imp else "") + (f" '{s[:70]}'" if s else "")
        out.append(line)
    return out


def show(title, begin, end=None, limit=None, every=False):
    print(f"== {title} {begin:#x}")
    for l in compact(begin, end, limit, every):
        print("  " + l)
