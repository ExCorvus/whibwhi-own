from oslib import *
e = exe()
# (b) indirect calls [reg+0x18] in the streaming functions with context
for fn in (0x2593560, 0x2590e60, 0xe9520, 0x9d9750, 0x258ca80):
    f = e.function_of(fn)
    ins = e.instructions(*f)
    for i, k in enumerate(ins):
        if k.mnemonic == "call" and ("+ 0x18]" in k.op_str or "+ 0x50]" in k.op_str or "+ 0x48]" in k.op_str or "+ 0x38]" in k.op_str or "+ 0xb0]" in k.op_str) or (k.mnemonic == "call" and k.op_str == "0x54bd9c0"):
            print(f"fn {fn:#x}: " + " | ".join(f"{x.address:x} {x.mnemonic} {x.op_str}" for x in ins[max(0, i - 5): i + 1])[:330])
print("refs 2592c50:", [(hex(s), hex(f)) for s, f, i in e.rip_references(0x2592c50)], ptr_refs([0x2592c50]))
