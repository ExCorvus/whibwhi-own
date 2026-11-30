import sys, re, struct
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s22_version_gates.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
# movabs r64, imm64 whose top word is 0x000a (10.x.y.z packed as 16-bit fields, major first)
for m in re.finditer(rb"[\x48\x49][\xb8-\xbf](.{6})\x0a\x00", text, re.S):
    a = m.start() + tva
    v = struct.unpack("<Q", text[m.start() + 2:m.start() + 10])[0]
    f = exe.function_of(a)
    if not f:
        continue
    try:
        i = exe.at(a)
    except ValueError:
        continue
    ver = f"{v >> 48}.{(v >> 32) & 0xffff}.{(v >> 16) & 0xffff}.{v & 0xffff}"
    out.write(f"{a:#x} fn {f[0]:#x}: {i.mnemonic} {i.op_str}  = {ver}\n")
# also 32-bit build numbers compared right after a call: cmp reg, 26100..26400 (0x65f4..0x6720)
for m in re.finditer(rb"\x81[\xf8-\xff](.)(.)\x00\x00", text, re.S):
    v = struct.unpack("<I", text[m.start() + 2:m.start() + 6])[0]
    if 22000 <= v <= 26500 or v in (25398,):
        a = m.start() + tva
        f = exe.function_of(a)
        if not f:
            continue
        try:
            i = exe.at(a)
        except ValueError:
            continue
        out.write(f"{a:#x} fn {f[0]:#x}: {i.mnemonic} {i.op_str}  (number {v})\n")
out.close()
