import sys
pat = sys.argv[2:] if len(sys.argv) > 2 else []
for l in open(sys.argv[1]).read().splitlines():
    if ("'" in l and "rva" in l) or " call " in l or "call  " in l or "-> fn" in l or any(p in l for p in pat):
        print(l)
