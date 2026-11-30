"""Read only: who calls a function of the program (direct calls and jumps), and the function each caller lies in."""
import sys

sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
for a in sys.argv[1:]:
    t = int(a, 16)
    sites = exe.callers_and_jumps(t)
    print(f"== {t:#x}: {len(sites)} call/jump site(s)")
    for s in sites[:40]:
        site = s if isinstance(s, int) else s[0]
        f = exe.function_of(site)
        print(f"  site {site:#x} in function {f[0]:#x}" if f else f"  site {site:#x}")
    for name in ("678f340", "678eb18"):
        rva = int(name, 16)
        raw = exe.read(rva, 120)
        try:
            text = raw.decode("utf-16-le").split("\0")[0]
        except UnicodeDecodeError:
            text = "?"
        print(f"  text at {rva:#x}: {text!r}")
    break
