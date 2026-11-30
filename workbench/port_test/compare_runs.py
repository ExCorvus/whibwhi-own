"""Compares the weave's logs of several port starts made one after the other with the same build.

    python compare_runs.py <run folder> <run folder> ...

Each folder holds run.err (the weave's port log) and timeline.txt (agent_port_run.ps1). Lines are compared by kind:
numbers, addresses and vkd3d's thread prefix are taken out. Prints, and writes next to the folders as
series-<first folder's time>.txt: a few numbers of each run, the kinds of lines not in every run, and the kinds that
say "no" in some way and came a different number of times. Local tool, not in the repository; the account name in a
path is written as <user>.
"""
import collections
import os
import re
import sys

ACCOUNT = os.path.basename(os.path.expanduser("~"))
PREFIX = re.compile(r"^[0-9a-f]{2,5}:")
HEX = re.compile(r"0x[0-9a-fA-F]+|\b[0-9A-F]{8,16}\b|\{[0-9a-fA-F-]{8,}[^}]*\}|\b(?=[0-9a-f]*[0-9])(?=[0-9a-f]*[a-f])[0-9a-f]{4,}\b")
NUM = re.compile(r"\d+(\.\d+)?")
SAYS_NO = re.compile(r"err:|fixme:|refus|not made|not provided|not implemented|not drawn|could not|cannot|"
                     r"not answered|not written|fault|exception|held|not there|failed|did not|invalid|unhandled|"
                     r"ignoring|out of|exceeds|not covered|not followed|not built", re.I)


def private(text):
    return text.replace(ACCOUNT, "<user>") if ACCOUNT else text


def kind(line):
    k = PREFIX.sub("", line.rstrip("\n"))
    k = HEX.sub("#", k)
    k = NUM.sub("#", k)
    return private(k[:170])


def last_number(lines, pattern, group=1):
    found = None
    for line in lines:
        m = pattern.search(line)
        if m:
            found = m.group(group)
    return found


def numbers(lines, folder):
    out = collections.OrderedDict()
    timeline = os.path.join(folder, "timeline.txt")
    if os.path.exists(timeline):
        with open(timeline, encoding="utf-8", errors="replace") as f:
            tl = [x.strip() for x in f if x.strip()]
        ran = [x for x in tl if re.match(r"^\s*[\d,]+ s:", x)]
        out["last timeline line"] = ran[-1] if ran else "-"
        out["T: notes"] = "; ".join(x for x in tl if x.startswith("T:")) or "none"
    out["log lines"] = len(lines)
    m = None
    for line in lines:
        mm = re.search(r"device slot 86 #(\d+): .*?; (\d+) made, (\d+) not so far", line)
        if mm:
            m = mm
    out["slot 86, last count"] = f"#{m.group(1)}: {m.group(2)} made, {m.group(3)} not" if m else "-"
    out["compute shaders handed back, last count"] = last_number(lines, re.compile(r"handed back unchanged - not made, nothing behind it; (\d+) so far")) or "-"
    out["dispatches held, last count"] = last_number(lines, re.compile(r"\(time (\d+)\) - held: nothing run")) or "-"
    out["pictures presented, last count"] = last_number(lines, re.compile(r"(\d+) frame\(s\) presented so far")) or "-"
    out["textures on the pool's own pages"] = sum(1 for x in lines if "on the pool's own pages at" in x and "lies on" in x)
    out["vkd3d err lines"] = sum(1 for x in lines if re.search(r"(^|:)err:", x))
    out["fault lines"] = sum(1 for x in lines if re.search(r"^\[fault\] (exception|C\+\+)|exception 0x", x))
    return out


def main(folders):
    runs = []
    for folder in folders:
        path = os.path.join(folder, "run.err")
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = f.readlines()
        counts = collections.Counter(kind(x) for x in lines)
        runs.append((os.path.basename(folder.rstrip("\\/")), lines, counts))
    names = [r[0] for r in runs]
    report = []
    say = report.append
    say(f"{len(runs)} runs: " + ", ".join(names))
    say("")
    say("== each run")
    for name, lines, _ in runs:
        say(f"-- {name}")
        for k, v in numbers(lines, [f for f in folders if f.rstrip('\\/').endswith(name)][0]).items():
            say(f"   {k}: {v}")
    all_kinds = set()
    for _, _, c in runs:
        all_kinds |= set(c)
    not_everywhere = sorted(k for k in all_kinds if any(k not in c for _, _, c in runs))
    say("")
    say(f"== kinds of lines not in every run: {len(not_everywhere)} (counts per run, in the order above)")
    for no_first in (True, False):
        for k in not_everywhere:
            if bool(SAYS_NO.search(k)) == no_first:
                say(f"   {'NO ' if no_first else '   '}{[c.get(k, 0) for _, _, c in runs]} {k}")
    in_all = [k for k in all_kinds if all(k in c for _, _, c in runs)]
    differ = sorted(k for k in in_all if SAYS_NO.search(k) and len({c[k] for _, _, c in runs}) > 1)
    same = [k for k in in_all if SAYS_NO.search(k) and len({c[k] for _, _, c in runs}) == 1]
    say("")
    say(f"== kinds that say 'no' in some way, in every run: {len(same) + len(differ)}; "
        f"the same number of times in every run: {len(same)}; a different number of times: {len(differ)}")
    for k in differ:
        say(f"   {[c[k] for _, _, c in runs]} {k}")
    text = "\n".join(report)
    print(text)
    first = names[0].split("-")[1:3] if names and names[0].count("-") >= 2 else ["x", "x"]
    out = os.path.join(os.path.dirname(folders[0].rstrip("\\/")), f"series-{'-'.join(first)}.txt")
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text + "\n")
    print(f"\nwritten: {private(out)}")


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(2)
    main(sys.argv[1:])
