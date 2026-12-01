# Groups the door's analysis (%LOCALAPPDATA%\whiwhi\door\analysis-<pid>.txt, on this PC only): what the code of every
# shader of the program's does, counted, sorted by what the door said about it. Reads only that file; prints counts.
# Usage: python door_analysis.py <analysis file> [fingerprint ...]
import re
import statistics
import sys
from collections import Counter

HEAD = re.compile(r"shader ([0-9a-f]{16}), (\d+) bytes \[([^\]]+)\]: (.*)")


def numbers(text, labels):
    out = {}
    for key, label in labels.items():
        m = re.search(re.escape(label) + r" (\d+)", text)
        out[key] = int(m.group(1)) if m else 0
    return out


def parse(path):
    shaders = {}
    order = []
    cur = None
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        m = HEAD.match(line)
        if m:
            fp = m.group(1)
            if fp in shaders:
                cur = None
                continue
            outcome = m.group(4)
            if outcome.startswith("made"):
                key = "made"
            else:
                key = outcome[len("not made: "):] if outcome.startswith("not made: ") else outcome
                key = re.split(r" at pc 0x|; ", key)[0]
            cur = {"fp": fp, "bytes": int(m.group(2)), "category": m.group(3), "outcome": outcome, "key": key,
                   "lines": [line]}
            shaders[fp] = cur
            order.append(fp)
            continue
        if cur is None or not line.startswith("  "):
            continue
        cur["lines"].append(line)
        s = line.strip()
        if s.startswith("shape:"):
            cur.update(numbers(s, {"instructions": "shape:", "branches": "instructions,", "barriers": "ends,"}))
            m = re.search(r"\((\d+) back", s)
            cur["loops"] = int(m.group(1)) if m else 0
            m = re.search(r"threads (\d+) x (\d+) x (\d+)", s)
            cur["threads"] = "x".join(m.groups()) if m else "?"
            m = re.search(r"(\d+) instructions", s)
            cur["instructions"] = int(m.group(1)) if m else 0
            m = re.search(r"(\d+) barriers", s)
            cur["barriers"] = int(m.group(1)) if m else 0
        elif s.startswith("reads:"):
            cur.update(numbers(s, {"r_buf": "reads: buffers", "r_pic": "pictures", "samples": "samples",
                                   "s_level": "at a level", "s_grad": "with derivatives",
                                   "s_implicit": "by neighbouring lanes", "s_compare": "compared",
                                   "gathers": "gathers", "ray": "ray tests", "r_lds": "group memory",
                                   "r_glob": "global memory"}))
        elif s.startswith("s0..s3"):
            # The first use listed. Since 2026-12-01 01:50 the door lists only reads of what s0..s3 hold at the start
            # ("s0..s3 as given at the start:"); before, every read the table does not name, also after the shader
            # wrote them itself, so there only the first is likely to be the value given at the start.
            m = re.match(r"s0\.\.s3[^:]*: (\S+) (\d+) at 0x([0-9a-f]+) as ([^;]+)", s)
            if m:
                cur["first_four"] = f"{m.group(1)} {m.group(2)} as {m.group(4)}"
        elif s.startswith("writes:"):
            head, _, atom = s.partition("atomics:")
            cur.update(numbers(head, {"w_buf": "writes: buffers", "w_pic": "pictures", "w_lds": "group memory",
                                      "w_glob": "global memory", "exports": "exports"}))
            cur.update(numbers(atom, {"a_buf": "buffers", "a_pic": "pictures", "a_lds": "group memory",
                                      "a_glob": "global memory"}))
        elif s.startswith("vector work:"):
            cur.update(numbers(s, {"float": "vector work: float", "trans": "transcendental", "f16": "16-bit float",
                                   "packed": "packed 16-bit", "int": "integer and bits", "lanefn": "lane functions",
                                   "xchg": "lane exchanges", "dpp": "DPP"}))
    return [shaders[fp] for fp in order]


def pct(n, total):
    return f"{(100 * n // total) if total else 0}%"


def describe(group, title):
    n = len(group)
    if not n:
        return
    sizes = [s["bytes"] for s in group]
    has = lambda f: sum(1 for s in group if f(s))
    print(f"{title}: {n} shaders, median {int(statistics.median(sizes))} bytes, largest {max(sizes)}")
    print(f"    ray tests {pct(has(lambda s: s.get('ray', 0)), n)}, samples {pct(has(lambda s: s.get('samples', 0)), n)}, "
          f"reads pictures {pct(has(lambda s: s.get('r_pic', 0)), n)}, writes pictures {pct(has(lambda s: s.get('w_pic', 0)), n)}, "
          f"writes buffers {pct(has(lambda s: s.get('w_buf', 0) or s.get('a_buf', 0)), n)}, "
          f"global memory {pct(has(lambda s: s.get('r_glob', 0) or s.get('w_glob', 0) or s.get('a_glob', 0)), n)}")
    print(f"    loops {pct(has(lambda s: s.get('loops', 0)), n)}, group memory {pct(has(lambda s: s.get('r_lds', 0) or s.get('w_lds', 0) or s.get('a_lds', 0)), n)}, "
          f"barriers {pct(has(lambda s: s.get('barriers', 0)), n)}, lane exchanges {pct(has(lambda s: s.get('xchg', 0) or s.get('dpp', 0) or s.get('lanefn', 0)), n)}, "
          f"16-bit float {pct(has(lambda s: s.get('f16', 0) or s.get('packed', 0)), n)}")
    shapes = Counter(s.get("threads", "?") for s in group).most_common(4)
    cats = Counter(s["category"] for s in group).most_common(5)
    print("    threads " + ", ".join(f"{k} ({v})" for k, v in shapes))
    print("    lanes " + ", ".join(f"{k} ({v})" for k, v in cats))
    total = lambda f: sum(s.get(f, 0) for s in group)
    print(f"    samples in all: {total('samples')}; at a level {total('s_level')}, with derivatives {total('s_grad')}, "
          f"by neighbouring lanes {total('s_implicit')}, compared {total('s_compare')}; gathers {total('gathers')}")
    first = Counter(s.get("first_four", "-") for s in group).most_common(4)
    print("    first use of s0..s3 " + "; ".join(f"{k} ({v})" for k, v in first))


def main():
    shaders = parse(sys.argv[1])
    wanted = sys.argv[2:]
    print(f"{len(shaders)} different shaders")
    keys = Counter(s["key"] for s in shaders)
    print("\n== by what the door said ==")
    for key, _ in keys.most_common(12):
        describe([s for s in shaders if s["key"] == key], key)
    print("\n== her two groups: the ones that read s0..s3 at their start, and all the others ==")
    a = [s for s in shaders if s["key"].startswith("the program reads a user register its table does not name")]
    describe(a, "reads s0..s3 at its start")
    describe([s for s in shaders if s not in a], "all the others")
    print("\n== the largest ==")
    for s in sorted(shaders, key=lambda s: -s["bytes"])[:12]:
        print(f"{s['fp']} {s['bytes']:6d} [{s['category']}] {s['key'][:70]}")
        print(f"    threads {s.get('threads')}, {s.get('instructions')} instructions, loops {s.get('loops')}, ray {s.get('ray')}, "
              f"samples {s.get('samples')}, pictures read {s.get('r_pic')} written {s.get('w_pic')}, buffers written "
              f"{s.get('w_buf')}, group memory {s.get('r_lds')}/{s.get('w_lds')}, float {s.get('float')}, transcendental "
              f"{s.get('trans')}, lane exchanges {s.get('xchg')}")
    for fp in wanted:
        for s in shaders:
            if s["fp"] == fp:
                print()
                print("\n".join(s["lines"]))


if __name__ == "__main__":
    main()
