import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for f in (0x25fab0, 0x13b3b10, 0x15b4ab0, 0xd86150, 0x1f77f70):
    b, e = exe.function_of(f)
    print(f"fn {b:#x} {e-b} B")
    for site in (0x25fbe1, 0x25fc4a, 0x13b3b9b, 0x13b3c3f, 0x15b668c, 0x15b6611, 0xd861d5, 0x1f77fd4):
        if b <= site < e:
            for i in exe.instructions(max(b, site - 0x30), site + 0x18):
                t = ""
                if "rip" in i.op_str:
                    try:
                        tgt = i.address + i.size + int(i.op_str.split("rip + ")[1].split("]")[0], 16)
                        s = exe.cstring(tgt)
                        if s and len(s) > 2 and s.isprintable(): t = "  ; '" + s[:40] + "'"
                    except Exception: pass
                print(f"   {i.address:#x} {i.mnemonic} {i.op_str}{t}")
            print("   --")
