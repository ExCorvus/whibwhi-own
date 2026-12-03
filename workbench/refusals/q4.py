import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
f = exe.function_of(0x1335a20)
ins = exe.instructions(*f)
print("fn 0x1335a20: instructions writing rsi or r15:")
for k, x in enumerate(ins):
    ops = x.op_str.split(",")[0].strip()
    if ops in ("rsi", "r15", "esi", "r15d") and x.mnemonic not in ("push", "pop", "cmp", "test"):
        print("   %8x %-7s %s" % (x.address, x.mnemonic, x.op_str[:70]))
print("first 40 instructions:")
for x in ins[:40]:
    print("   %8x %-7s %s" % (x.address, x.mnemonic, x.op_str[:70]))
g = exe.function_of(0x18641f)
gi = exe.instructions(*g)
k = next(i for i, x in enumerate(gi) if x.address == 0x18641f)
print("fn %#x-%#x around the call at 0x18641f:" % g)
for x in gi[k - 12:k + 4]:
    print("   %8x %-7s %s" % (x.address, x.mnemonic, x.op_str[:70]))
