import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\net_yes\r1.txt", "w")
def texts_in(b, e):
    seen = []
    for i in exe.instructions(b, e):
        if "rip" in i.op_str and i.mnemonic in ("lea", "mov"):
            try:
                t = exe.rip_target(i) if hasattr(exe, "rip_target") else None
            except Exception:
                t = None
            if t is None:
                import re
                m = re.search(r"rip \+ (0x[0-9a-f]+)\]", i.op_str)
                if not m: continue
                t = i.address + i.size + int(m.group(1), 16)
            try:
                s = exe.cstring(t)
            except Exception:
                s = None
            if s and len(s) >= 4 and all(32 <= ord(c) < 127 for c in s):
                seen.append((hex(i.address), s[:90]))
    return seen
for f in (0x41d3170, 0x41e3be0, 0x28c7320, 0x58aaf80, 0x55f6360, 0x41e2dd0, 0x41e2fc0, 0x41e6680):
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x200)
    out.write(f"\n== fn {b:#x}-{e:#x} ({e-b} B)\n")
    try:
        rb = exe.reached_by(b, 3)
    except Exception as ex:
        rb = [str(ex)]
    out.write("reached_by: " + repr([tuple(hex(x) if isinstance(x, int) else x for x in t) if isinstance(t, tuple) else t for t in rb[:14]]) + "\n")
    for a, s in texts_in(b, e)[:25]:
        out.write(f"  text at {a}: {s!r}\n")
out.close()
