# Lists every instruction that names one data address (read only). Usage: ref.py <rva> [<rva> ...]. Local tool in WORK.
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for a in sys.argv[1:]:
    t = int(a, 16)
    refs = exe.rip_references(t)
    print("== %#x: %d references" % (t, len(refs)))
    for addr, fn, ins in refs[:40]:
        print("  %8x %-6s %-50s fn %#x" % (addr, ins.mnemonic, ins.op_str[:50], fn))
