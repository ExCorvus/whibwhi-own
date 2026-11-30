import sys
from h import *
# who calls the global device (0x8759d00) at a given vtable offset
offs = [int(x, 16) for x in sys.argv[1:]]
refs = im.rip_references(0x8759d00)
funcs = sorted(set(r[1] for r in refs))
print("functions reading the device pointer:", len(funcs))
for f in funcs:
    fb = im.function_of(f)
    ins = im.instructions(fb[0], fb[1])
    for i, x in enumerate(ins):
        if x.mnemonic == "call" and "qword ptr [r" in x.op_str:
            for o in offs:
                if x.op_str.endswith(f"+ {o:#x}]"):
                    # check a device load shortly before
                    back = ins[max(0, i - 12):i]
                    if any(im.rip_target(b) == 0x8759d00 for b in back):
                        print(f"{o:#x}", hex(x.address), "fn", hex(fb[0]))
