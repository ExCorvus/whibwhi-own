import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\n2_slot57.txt", "w")
b, e = exe.function_of(0x247757e)
out.write(f"fn {b:#x}-{e:#x} reached_by {[tuple(hex(x) if x else None for x in r) for r in exe.reached_by(b, 1)[:8]]}\n")
for i in exe.instructions(0x247757e - 0x90, 0x247757e + 0x30):
    out.write(f"{i.address:#x} {i.mnemonic} {i.op_str}\n")
refs = exe.rip_references(b)
out.write(f"lea/refs to fn start: {[(hex(s), hex(f) if f else None) for s, f, _ in refs[:8]]}\n")
out.close()
