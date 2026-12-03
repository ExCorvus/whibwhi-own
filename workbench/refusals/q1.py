import sys
sys.path.insert(0, r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\refusals")
sys.argv = ["x"]
exec(open(r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\refusals\bin_points.py").read().split("items = json.load")[0])
for t in (0x13363b0, 0x1335a20):
    print("callers of %#x:" % t, [(hex(s), hex(f) if f else None, h) for s, f, h in callers_of(t)])
f = exe.function_of(0x1335a20)
ins = exe.instructions(*f)
for k, x in enumerate(ins):
    if x.op_str.strip() == "0x133609a":
        print("branch to 0x133609a at %#x (%s)" % (x.address, x.mnemonic))
        for y in ins[max(k - 14, 0):k + 1]:
            print("   %8x %-7s %s" % (y.address, y.mnemonic, y.op_str[:70]))
