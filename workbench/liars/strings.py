import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
pat = re.compile(rb"[\x20-\x7e]{4,}")
data = exe.data
secs = exe.sections
print(secs[:10] if isinstance(secs, list) else secs)
words = re.compile(rb"(?i)(white|black|dummy|default.?tex|null.?tex|1x1|grey|gray|flatnormal|flat_normal|lut|ramp|noise|stub.?tex|placeholder|missing)")
with open(f"{OUT}\\strings_hits.txt", "w") as fh:
    for m in pat.finditer(data):
        s = m.group()
        if words.search(s) and len(s) < 120:
            fh.write(f"{m.start():#x} {s.decode()}\n")
