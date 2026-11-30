# Prints parts of the program file for one report (read only). Usage: look.py fn <rva> | at <rva> <before> <after>
# | texts <rva>. Local tool in WORK; its output is not copied into any report (prose only there).
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")

def text_at(t):
    try:
        raw = exe.read(t, 120)
    except Exception:
        return None
    s = raw.split(b"\0")[0]
    if len(s) >= 4 and all(32 <= c < 127 for c in s):
        return s.decode()
    if len(raw) >= 8 and raw[1] == 0 and raw[3] == 0:
        w = raw.decode("utf-16-le", "ignore").split("\0")[0]
        if len(w) >= 4 and all(32 <= ord(c) < 127 for c in w):
            return "(wide) " + w
    return None

def show(ins, mark=None):
    t = exe.rip_target(ins)
    extra = ""
    if t is not None:
        s = text_at(t)
        extra = "  ; %#x" % t + (" %r" % s[:60] if s else "")
    print(("=>" if ins.address == mark else "  ") + "%8x %-7s %s%s" % (ins.address, ins.mnemonic, ins.op_str[:60], extra))

args = sys.argv[1:]
while args:
    cmd = args.pop(0)
    if cmd == "fn":
        a = int(args.pop(0), 16)
        f = exe.function_of(a)
        print("-- fn %#x-%#x" % f if f else "-- no function at %#x" % a)
        if f:
            for i in exe.instructions(*f):
                show(i)
    elif cmd == "at":
        a = int(args.pop(0), 16); before = int(args.pop(0)); after = int(args.pop(0))
        f = exe.function_of(a)
        ins = exe.instructions(*f) if f else exe.instructions(a, a + 0x100)
        k = next(i for i, x in enumerate(ins) if x.address >= a)
        print("-- around %#x (fn %s)" % (a, "%#x-%#x" % f if f else "?"))
        for x in ins[max(k - before, 0):k + after]:
            show(x, a)
    elif cmd == "head":
        a = int(args.pop(0), 16); n = int(args.pop(0))
        f = exe.function_of(a)
        print("-- head of fn %s" % ("%#x-%#x" % f if f else "?"))
        for x in exe.instructions(a, (f[1] if f else a + 0x200))[:n]:
            show(x)
