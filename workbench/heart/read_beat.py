# Who makes the heart beat: its two callers, the thread it runs on, what paces that thread. Read only.
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\heart\heart_beat.txt"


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


def listing(out, f, limit=400):
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x80)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e - b} B)\n")
    for i in exe.instructions(b, e)[:limit]:
        t = exe.rip_target(i)
        note = ""
        if t is not None:
            imp = exe.import_at(t)
            x = text_at(t)
            note = f"  ; {t:#x}" + (f" import {imp[0]}!{imp[1]}" if imp else "") + (f" text {x!r}" if x else "")
        out.write(f"  {i.address:8x}  {i.mnemonic:8} {i.op_str}{note}\n")
    try:
        rb = exe.reached_by(b, 2)
        out.write("  callers: " + repr([tuple(hex(x) if isinstance(x, int) else x for x in c) for c in rb][:12]) + "\n")
    except Exception as ex:
        out.write(f"  callers: {ex}\n")


with open(OUT, "w", encoding="utf-8") as out:
    for f in (0x537f810, 0x43ae230, 0x221c1f0, 0x2215ea0):
        listing(out, f)
    out.write("\n== every instruction naming the thread start 0x2215ea0:\n")
    for ref in exe.rip_references(0x2215ea0):
        out.write(f"  {ref}\n")
    out.write("\n== every instruction naming 0x537f810 / 0x43ae230 (pointers to them):\n")
    for t in (0x537f810, 0x43ae230, 0x221c1f0):
        for ref in exe.rip_references(t):
            out.write(f"  {t:#x}: {ref}\n")
print("ok")
