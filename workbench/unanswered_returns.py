import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
x = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
crash = {0x161b950: "crash fn", 0xeadcd0: "UI value fn", 0xea8c90: "UI kind fn", 0xea7550: "UI tree builder", 0x161bbf0: "Sprite other branch", 0x124a450: "value maker"}
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\unanswered_returns.txt", "w")
for line in open(r"C:\Users\<user>\AppData\Local\Temp\opencode\unanswered_returns.tsv"):
    name, ret = line.rstrip("\n").split("\t")
    rva = int(ret, 16) - 0x140000000
    r = x.function_of(rva)
    b = r[0] if r else None
    up = x.reached_by(b, 2)[:6] if b is not None else []
    callers = sorted({c[1] for c in up if c[1]})
    hit = [crash[c] for c in ([b] + callers) if c in crash]
    out.write(f"{name}: returns to {rva:#x} in fn {b:#x} ({(r[1]-r[0]) if r else 0} B); callers {[hex(c) for c in callers]}{' <-- ' + ', '.join(hit) if hit else ''}\n")
out.close()
