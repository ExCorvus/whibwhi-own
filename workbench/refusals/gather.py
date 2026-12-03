# Gathers the data points for one report (read only). Local tool in WORK.
# gather.py ID [--code FILE:LINE[:BEFORE:AFTER]]... [--rec REGEX] [--log REGEX] [--bin] [--max N]
import glob, os, re, sys

WORK = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work"
GT = r"C:\Users\<user>\AppData\Local\whiwhi\game-tests"
LOGS = {"port": WORK + r"\port_test\port-20261130-013527\run.err",
        "boot1": GT + r"\run-20261130-013117\run.err",
        "boot2": GT + r"\run-20261130-013142\run.err"}
REC = [r"E:\whiwhi\FINDINGS.md", r"E:\whiwhi\docs\SEQUENCE.md", r"E:\whiwhi\docs\INDEX.md",
       r"E:\whiwhi\docs\SHADER-TRANSLATOR.md"] + sorted(glob.glob(r"E:\whiwhi\docs\console-libs\*.md"))

def clean(s, n=200):
    s = s.replace("<user>", "<user>").rstrip("\n")
    return s if len(s) <= n else s[:n] + " ..."

args = sys.argv[1:]
iid = args.pop(0)
codes, recs, logs, show_bin, maxn = [], [], [], False, 8
while args:
    a = args.pop(0)
    if a == "--code": codes.append(args.pop(0))
    elif a == "--rec": recs.append(args.pop(0))
    elif a == "--log": logs.append(args.pop(0))
    elif a == "--bin": show_bin = True
    elif a == "--max": maxn = int(args.pop(0))

inv = open(WORK + r"\refusals\INVENTORY.md", encoding="utf-8").read().splitlines()
k = next((i for i, l in enumerate(inv) if re.match(r"#+ %s\b" % re.escape(iid), l)), None)
if k is not None:
    print("== inventory")
    for l in inv[k:k + 14]:
        if l.startswith("## ") and l is not inv[k]:
            break
        if l.startswith("### ") and l is not inv[k]:
            break
        print(clean(l, 330))
if show_bin:
    p = WORK + r"\refusals\bin\%s.txt" % iid
    if os.path.exists(p):
        print("== program file (bin\\%s.txt), without the instruction lines" % iid)
        for l in open(p, encoding="utf-8"):
            if l.startswith("      ") or l.startswith("  =>"):
                continue
            print(clean(l, 230))
for c in codes:
    parts = c.split(":")
    if len(parts) >= 3 and parts[0].endswith(("cpp", "h", "hpp", "c")) is False:
        parts = [parts[0] + ":" + parts[1]] + parts[2:]
    path, line = parts[0], int(parts[1])
    before = int(parts[2]) if len(parts) > 2 else 12
    after = int(parts[3]) if len(parts) > 3 else 25
    full = path if os.path.isabs(path) else os.path.join(r"E:\whiwhi", path)
    lines = open(full, encoding="utf-8", errors="replace").read().splitlines()
    print("== code %s %d-%d" % (path, max(line - before, 1), min(line + after, len(lines))))
    for n in range(max(line - before, 1), min(line + after, len(lines)) + 1):
        print("%d: %s" % (n, clean(lines[n - 1], 170)))
for r in recs:
    print("== record /%s/" % r)
    rx = re.compile(r, re.I)
    for f in REC:
        hits = [(n, l) for n, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1) if rx.search(l)]
        for n, l in hits[:maxn]:
            print("%s:%d: %s" % (os.path.relpath(f, r"E:\whiwhi"), n, clean(l.strip(), 190)))
        if len(hits) > maxn:
            print("%s: ... %d more" % (os.path.relpath(f, r"E:\whiwhi"), len(hits) - maxn))
for r in logs:
    print("== logs /%s/" % r)
    rx = re.compile(r)
    for name, p in LOGS.items():
        hits = [(n, l) for n, l in enumerate(open(p, encoding="utf-8", errors="replace"), 1) if rx.search(l)]
        print("%s: %d" % (name, len(hits)))
        for n, l in hits[:3]:
            print("  %d: %s" % (n, clean(l, 260)))
