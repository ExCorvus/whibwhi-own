import sys, collections, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s13_special.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
pats = {
    "syscall": (rb"\x0f\x05", "syscall"), "sysenter": (rb"\x0f\x34", "sysenter"), "int 0x2e": (rb"\xcd\x2e", "int"),
    "int 0x29 (fast fail)": (rb"\xcd\x29", "int"), "int 0x2c (assert)": (rb"\xcd\x2c", "int"),
    "int other": (rb"\xcd[\x00-\x28\x2a\x2b\x2d\x2f-\xff]", "int"), "ud2": (rb"\x0f\x0b", "ud2"),
    "rdtsc": (rb"\x0f\x31", "rdtsc"), "rdtscp": (rb"\x0f\x01\xf9", "rdtscp"), "cpuid": (rb"\x0f\xa2", "cpuid"),
    "xgetbv": (rb"\x0f\x01\xd0", "xgetbv"), "rdpmc": (rb"\x0f\x33", "rdpmc"), "monitorx": (rb"\x0f\x01\xfa", "monitorx"),
    "mwaitx": (rb"\x0f\x01\xfb", "mwaitx"), "clzero": (rb"\x0f\x01\xfc", "clzero"), "rdpid": (rb"\xf3\x0f\xc7[\xf8-\xff]", "rdpid"),
    "rdrand": (rb"\x0f\xc7[\xf0-\xf7]", "rdrand"), "rdseed": (rb"\x0f\xc7[\xf8-\xff]", "rdseed"), "xbegin": (rb"\xc7\xf8", "xbegin"),
    "hlt": (rb"\xf4", "hlt"), "rdmsr": (rb"\x0f\x32", "rdmsr"), "wrmsr": (rb"\x0f\x30", "wrmsr"), "swapgs": (rb"\x0f\x01\xf8", "swapgs"),
    "rd/wr fs/gs base": (rb"\xf3(?:[\x40-\x4f])?\x0f\xae[\xc0-\xdf]", None), "gs: access": (rb"\x65(?:[\x40-\x4f])?[\x8b\x89\xa1\xa3\x03\x2b\x3b\x39\x83\xff\xc7\x80\x8a\x88]", None),
    "invlpg/lgdt etc": (rb"\x0f\x01[\x10-\x3f]", None), "xsave/xrstor": (rb"(?:[\x40-\x4f])?\x0f\xae[\x20-\x2f\x60-\x6f\xa0-\xaf]", None),
    "pause": (rb"\xf3\x90", "pause"), "lfence": (rb"\x0f\xae\xe8", "lfence"), "mfence": (rb"\x0f\xae\xf0", "mfence"),
    "clflushopt": (rb"\x66\x0f\xae[\x38-\x3f\x78-\x7f\xb8-\xbf]", "clflushopt"), "prefetchw": (rb"\x0f\x0d", "prefetchw"),
    "movabs high constant": (rb"[\x48\x49][\xb8-\xbf]", "movabs"),
}
fcache = {}
def ins_at(a):
    f = exe.function_of(a)
    key = f if f else None
    if key is None:
        return None, None
    if key not in fcache:
        if len(fcache) > 20000:
            fcache.clear()
        fcache[key] = {i.address: i for i in exe.instructions(key[0], key[1])}
    return fcache[key].get(a), key[0]

for name, (pat, mn) in pats.items():
    hits = [m.start() + tva for m in re.finditer(pat, text, re.S)]
    conf = collections.Counter(); ex = []
    check = hits if len(hits) <= 4000 else hits[:: max(1, len(hits) // 4000)]
    nconf = 0
    for a in check:
        i, f = ins_at(a)
        if i is None:
            continue
        if mn is None or i.mnemonic.startswith(mn):
            if name == "movabs high constant":
                try:
                    v = int(i.op_str.split(",")[1], 16)
                except Exception:
                    continue
                if not (0x100000000 <= v < 0x1000000000000) or v in (0x7fffffffffff, 0xffffffffffff):
                    continue
            nconf += 1
            conf[f] += 1
            if len(ex) < 12:
                ex.append(f"{a:#x} fn {f:#x}: {i.mnemonic} {i.op_str}")
    scale = len(hits) / max(1, len(check))
    out.write(f"\n{name}: byte hits {len(hits)}, confirmed {nconf}{' (sampled x%.0f)' % scale if scale > 1 else ''}, functions {len(conf)}\n")
    for e in ex:
        out.write("   " + e + "\n")
out.close()
