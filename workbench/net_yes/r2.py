import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\net_yes\r2.txt", "w")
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
def look(f, depth, seen):
    if depth < 0 or f in seen: return
    seen.add(f)
    r = exe.function_of(f)
    b, e = r if r else (f, f + 0x100)
    texts = []
    calls = 0
    for i in exe.instructions(b, min(e, b + 0x3000)):
        if i.mnemonic == "call": calls += 1
        m = re.search(r"\[rip ([+-]) (0x[0-9a-f]+)\]", i.op_str)
        if m and i.mnemonic in ("lea", "mov"):
            off = int(m.group(2), 16) * (1 if m.group(1) == "+" else -1)
            s = text_at(i.address + i.size + off)
            if s: texts.append(s[:70])
    callers = []
    try:
        callers = [c[1] for c in exe.reached_by(b, 1) if isinstance(c, tuple) and c[1]]
    except Exception:
        pass
    out.write(f"{'  '*(3-depth)}fn {b:#x} ({e-b} B, {calls} calls) callers {[hex(c) for c in callers[:6]]} texts {texts[:10]}\n")
    for c in callers[:6]:
        look(c, depth - 1, seen)
for f in (0x41d3170, 0x41e3be0, 0x28c63c0, 0x55ea1b0, 0x41e2950, 0x41e2c20, 0x41e32b0, 0x41e64e0, 0x1dec210):
    out.write(f"\n### start {f:#x}\n")
    look(f, 3, set())
out.close()
