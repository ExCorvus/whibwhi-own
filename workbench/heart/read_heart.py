# Reads the program's heart (fn 0x6d8da0) from the original program file, read only, and writes:
#   heart_listing.txt - its instructions with the addresses they name
#   heart_jobs.txt    - for each call it makes: how far its work reaches (functions, imports, texts, pointer calls)
# Local tool in WORK, not in the repository. Nothing of the game is written anywhere else.
import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\heart"
HEART = 0x6d8da0

exe = Image(EXE)
sections = getattr(exe, "sections", [])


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


def bounds(f):
    r = exe.function_of(f)
    return r if r else (f, f + 0x40)


summary_cache = {}


def one(f):
    """What one function does by itself: direct callees, imports, pointer calls, virtual calls, texts, globals."""
    if f in summary_cache:
        return summary_cache[f]
    b, e = bounds(f)
    s = {"begin": b, "end": e, "calls": [], "imports": [], "pointer_calls": [], "virtual": 0, "texts": [],
         "writes": set(), "reads": set(), "tail": None}
    try:
        ins = exe.instructions(b, min(e, b + 0x6000))
    except Exception:
        ins = []
    for i in ins:
        t = exe.rip_target(i)
        if i.mnemonic in ("call", "jmp"):
            op = i.operands[0] if i.operands else None
            if op is not None and op.type == X86_OP_IMM:
                if i.mnemonic == "call":
                    s["calls"].append(op.imm)
                elif not (b <= op.imm < e):
                    s["tail"] = op.imm
                    s["calls"].append(op.imm)
            elif op is not None and op.type == X86_OP_MEM:
                if op.mem.base == X86_REG_RIP and t is not None:
                    imp = exe.import_at(t)
                    if imp:
                        s["imports"].append(f"{imp[0]}!{imp[1]}")
                    else:
                        s["pointer_calls"].append(t)
                else:
                    s["virtual"] += 1
            continue
        if t is not None:
            if i.mnemonic == "lea":
                x = text_at(t)
                if x:
                    s["texts"].append(x[:60])
            mem0 = i.operands[0] if i.operands else None
            if mem0 is not None and mem0.type == X86_OP_MEM and mem0.mem.base == X86_REG_RIP:
                s["writes"].add(t)
            else:
                s["reads"].add(t)
    summary_cache[f] = s
    return s


def reach(f, depth=6, cap=600):
    """Everything a call reaches through direct calls and jump pieces, down to `depth` levels."""
    seen, frontier = set(), [f]
    imports, texts, pointer_calls, virtual = {}, [], set(), 0
    for _ in range(depth):
        nxt = []
        for g in frontier:
            if g in seen or len(seen) >= cap:
                continue
            seen.add(g)
            s = one(g)
            for imp in s["imports"]:
                imports[imp] = imports.get(imp, 0) + 1
            for x in s["texts"]:
                if x not in texts:
                    texts.append(x)
            pointer_calls.update(s["pointer_calls"])
            virtual += s["virtual"]
            nxt.extend(c for c in s["calls"] if c not in seen)
        frontier = nxt
    return seen, imports, texts, pointer_calls, virtual


with open(OUT + r"\heart_listing.txt", "w", encoding="utf-8") as out:
    b, e = bounds(HEART)
    out.write(f"fn {b:#x}-{e:#x} ({e - b} bytes)\n")
    for i in exe.instructions(b, e):
        t = exe.rip_target(i)
        note = ""
        if t is not None:
            imp = exe.import_at(t)
            x = text_at(t)
            note = f"  ; {t:#x}" + (f" import {imp[0]}!{imp[1]}" if imp else "") + (f" text {x!r}" if x else "")
        out.write(f"  {i.address:8x}  {i.mnemonic:8} {i.op_str}{note}\n")
    out.write("\ncallers of the heart:\n")
    for c in exe.reached_by(HEART, 3):
        out.write(f"  {tuple(hex(x) if isinstance(x, int) else x for x in c)}\n")

with open(OUT + r"\heart_jobs.txt", "w", encoding="utf-8") as out:
    h = one(HEART)
    out.write(f"the heart fn {h['begin']:#x}: {len(h['calls'])} direct calls, {h['virtual']} calls through an object, "
              f"pointer calls {[hex(p) for p in h['pointer_calls']]}, globals written {sorted(hex(w) for w in h['writes'])}, "
              f"globals read {sorted(hex(r) for r in h['reads'])}\n\n")
    for n, c in enumerate(h["calls"], 1):
        cb, ce = bounds(c)
        seen, imports, texts, pointer_calls, virtual = reach(c)
        s = one(c)
        out.write(f"[{n}] call {c:#x} (fn {cb:#x}-{ce:#x}, {ce - cb} B; itself: {len(s['calls'])} calls, "
                  f"{s['virtual']} through objects, writes {len(s['writes'])} globals, reads {len(s['reads'])})\n")
        out.write(f"     reaches {len(seen)} functions (6 levels, cap 600); calls through objects in them: {virtual}; "
                  f"pointer calls: {len(pointer_calls)}\n")
        if imports:
            top = sorted(imports.items(), key=lambda kv: (-kv[1], kv[0]))
            out.write("     imports: " + ", ".join(f"{k} x{v}" for k, v in top[:40]) + "\n")
        if texts:
            out.write("     texts: " + " | ".join(texts[:25]) + "\n")
        out.write("\n")
print("ok")
