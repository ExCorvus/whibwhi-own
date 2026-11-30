# What paces the heart's thread, and whom the heart wakes each beat. Read only.
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\heart\heart_pace.txt"


def fn(f):
    r = exe.function_of(f)
    return r if r else (f, f + 0x40)


def listing(out, f, limit=160):
    b, e = fn(f)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e - b} B)\n")
    for i in exe.instructions(b, e)[:limit]:
        t = exe.rip_target(i)
        note = ""
        if t is not None:
            imp = exe.import_at(t)
            note = f"  ; {t:#x}" + (f" import {imp[0]}!{imp[1]}" if imp else "")
        out.write(f"  {i.address:8x}  {i.mnemonic:8} {i.op_str}{note}\n")


def callers_of_import(name):
    """Every call site of an import named `name` (direct `call [rip+slot]`), with its function."""
    slots = []
    for lib, functions in exe.imports():
        for f in functions:
            if isinstance(f, tuple) and len(f) >= 2 and f[1] == name:
                slots.append(f[0])
    return slots


with open(OUT, "w", encoding="utf-8") as out:
    imp = exe.import_at(0x6793550)
    out.write(f"import slot 0x6793550 = {imp}\n")
    for f in (0x5594650, 0x92eca0, 0x43a6b40):
        listing(out, f)
    # within fn 0x43a6b40's direct callees: where is ReleaseSemaphore called, with which handle
    b, e = fn(0x43a6b40)
    callees = set()
    for i in exe.instructions(b, e):
        if i.mnemonic == "call" and i.operands and i.operands[0].type == X86_OP_IMM:
            callees.add(i.operands[0].imm)
    out.write("\n== fn 0x43a6b40's direct callees: " + ", ".join(hex(c) for c in sorted(callees)) + "\n")
    for c in sorted(callees):
        cb, ce = fn(c)
        for i in exe.instructions(cb, ce):
            t = exe.rip_target(i)
            if i.mnemonic in ("call", "jmp") and t is not None:
                imp = exe.import_at(t)
                if imp and imp[1] in ("ReleaseSemaphore", "SetEvent", "WaitForSingleObjectEx", "WaitForSingleObject",
                                      "QueryPerformanceCounter", "Sleep", "SleepEx"):
                    out.write(f"  in fn {cb:#x}: {i.address:#x} calls {imp[1]}\n")
                    listing(out, cb, 120)
print("ok")
