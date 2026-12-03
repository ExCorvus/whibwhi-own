import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s14_weird.txt", "w")
def dump(a, n=60, title=""):
    f = exe.function_of(a)
    out.write(f"\n=== {title} {a:#x} pdata {('%#x-%#x' % f) if f else 'none'}; reached_by {[(hex(s), hex(x) if x else None, hex(p) if p else None) for s, x, p in exe.reached_by(a, 1)[:6]]}\n")
    for i in exe.instructions(a, a + 0x400, limit=n):
        out.write("  " + exe.text(i) + "\n")
        if i.mnemonic in ("ret", "jmp") and n < 40:
            break
for a in (0x5b94c00, 0x2592c40, 0x5c60800, 0x43adc30):
    dump(a, 14, "thread start without pdata")
dump(0x4fb0ad0, 90, "monitorx/mwaitx")
dump(0x21a2911, 40, "cpuid A")
dump(0x55dd4f4, 25, "TLS callback 1")
dump(0x55e2ebc, 25, "TLS callback 2")
dump(0x56a1ec8, 30, "entry point")
out.close()
