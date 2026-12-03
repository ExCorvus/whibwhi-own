import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
sites = {"C132":[0x2478b9e,0x2478c93],"C131":[0x2478bbf,0x2478cb4],"C146":[0x3210d],"C142":[0x329e3],"C126":[0x32638],
         "C75":[0x3281a],"C47":[0x328b8],"C48":[0x32960],"C44":[0x32321],"C70":[0x33390],"C74":[0x2484b0c],
         "C72":[0x2482b31,0x6c6672],"C71":[0x4ed46a4,0x2490030]}
ARG = re.compile(r"^(e?[cd]x|r[cd]x|[re]?[cd]l|r8[dbw]?|r9[dbw]?|.*\[rsp \+ 0x2[08]\])")
for k, lst in sites.items():
    for s in lst:
        fr = exe.function_of(s)
        b, e = fr if fr else (s - 0x80, s + 0x40)
        ins = list(exe.instructions(max(b, s - 0x60), s + 0x30))
        idx = [i for i, x in enumerate(ins) if x.address == s]
        if not idx:
            print(k, hex(s), "no instruction starts here; fn", hex(b)); continue
        j = idx[0]
        call = ins[j]
        before = [x for x in ins[max(0, j - 10):j] if x.mnemonic in ("mov","lea","xor","movzx","movabs","vmovaps","vmovups") and ARG.match(x.op_str.split(",")[0].strip())]
        after = ins[j + 1:j + 4]
        used = any(re.search(r"\b(eax|rax|al)\b", x.op_str) and not x.op_str.startswith(("eax","rax")) for x in after[:2]) or any(x.mnemonic in ("test","cmp") and re.search(r"\b(eax|rax|al)\b", x.op_str) for x in after[:2])
        print(f"{k} call {s:#x} in fn {b:#x}: {call.mnemonic} {call.op_str} | result read after: {'YES' if used else 'no'}")
        print("   args: " + " ; ".join(f"{x.mnemonic} {x.op_str}" for x in before[-6:]))
        print("   next: " + " ; ".join(f"{x.mnemonic} {x.op_str}" for x in after))
