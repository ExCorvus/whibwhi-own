# Lines up the door's readings (%LOCALAPPDATA%\whiwhi\door\readings-<pid>.txt, on this PC only) so that the place
# where a shader states its settings can be found: per shader, what its code shows beside the words of its record.
# Reads only that file; prints a compact table. Usage: python door_readings.py <readings file> [mode]
import re
import sys


def parse(path):
    shaders = []
    cur = None
    section = None
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        if line.startswith("shader "):
            cur = {"head": line, "words": {}, "sections": {}}
            shaders.append(cur)
            section = None
            continue
        if cur is None:
            continue
        m = re.match(r"  ([^(]+?) \(\+0x([0-9a-f]+) to \+0x([0-9a-f]+)\):", line)
        if m:
            section = m.group(1)
            cur["sections"][section] = (int(m.group(2), 16), int(m.group(3), 16))
            continue
        m = re.match(r"    \+0x([0-9a-f]+)((?: [0-9a-f]{8})+)", line)
        if m and section:
            at = int(m.group(1), 16)
            for i, w in enumerate(m.group(2).split()):
                cur["words"][at + 4 * i] = int(w, 16)
            continue
        section = None
        s = line.strip()
        if s.startswith("'PSV0'"):
            m = re.search(r"lanes (\d+) to (\d+), threads (\d+) x (\d+) x (\d+)", s)
            cur["lanes"] = (int(m.group(1)), int(m.group(2)))
            cur["threads"] = tuple(int(m.group(i)) for i in (3, 4, 5))
        elif s.startswith("entry of kind 0x12:"):
            cur["k12"] = s.split(":", 1)[1].split()
        elif s.startswith("module:"):
            m = re.search(r"record at \+0x([0-9a-f]+); code at \+0x([0-9a-f]+), (\d+) bytes", s)
            cur["record"] = int(m.group(1), 16)
            cur["code"] = int(m.group(2), 16)
            cur["code_bytes"] = int(m.group(3))
            m = re.search(r"header place \+0x([0-9a-f]+)", s)
            cur["place"] = int(m.group(1), 16)
        elif s.startswith("first table"):
            cur["first"] = re.findall(r"\{(\d+), (\d+), (\d+), (\d+), ([0-9a-f]{8})\}", s)
        elif s.startswith("second table"):
            cur["second"] = re.findall(r"\{([0-9a-f]{8}), (\d+), (\d+), ([0-9a-f]{8}), ([0-9a-f]{8})\}", s)
        elif s.startswith("the code shows:"):
            m = re.search(r"32-lane forms (\d+), 64-lane forms (\d+), lane by lane (\w+); EXEC written (\d+) times; group memory used (\d+) times", s)
            cur["w32"], cur["w64"] = int(m.group(1)), int(m.group(2))
            cur["lanes_used"] = m.group(3) == "yes"
            cur["lds"] = int(m.group(5))
        elif s.startswith("read at its start:"):
            m = re.match(r"read at its start: (.*); thread numbers: (.*)", s)
            cur["reads"] = m.group(1).split() if m.group(1) != "nothing" else []
            cur["tids"] = m.group(2).split() if m.group(2) != "none" else []
    return shaders


def table_regs(sh):
    regs = set()
    for kind, off, count, reg, last in sh.get("first", []):
        kind, count, last = int(kind), int(count), int(last, 16)
        if kind == 4:
            continue
        n = count if kind == 0 else 2 if kind == 1 else 1
        r = last & 0xFF
        regs.update(range(r, r + n))
    return regs


def main():
    path = sys.argv[1]
    mode = sys.argv[2] if len(sys.argv) > 2 else "table"
    shaders = parse(path)
    print(f"{len(shaders)} shaders")
    for i, sh in enumerate(shaders):
        rec = sh["record"]
        outcome = "MADE" if ": made" in sh["head"] else "wait"
        extra = [r for r in sh.get("reads", []) if "(table)" not in r and not r.startswith("exec")]
        top = max(table_regs(sh)) if table_regs(sh) else -1
        rw = [sh["words"].get(rec + 4 * k, None) for k in range(28)]
        if mode == "table":
            print(f"#{i:02d} {outcome} thr={sh['threads']} lanes={sh['lanes']} w32={sh['w32']} w64={sh['w64']} "
                  f"lds={sh['lds']} tids={','.join(sh['tids'])} tabletop=s{top} extra={','.join(extra)} "
                  f"rec=+0x{rec:x} code=+0x{sh['code']:x}")
        elif mode == "record":
            print(f"#{i:02d} {outcome} w32={sh['w32']} w64={sh['w64']} extra={','.join(extra)} lds={sh['lds']} "
                  f"tids={','.join(sh['tids'])} thr={sh['threads']}")
            print("     " + " ".join("--------" if w is None else f"{w:08x}" for w in rw[:14]))
            print("     " + " ".join("--------" if w is None else f"{w:08x}" for w in rw[14:]))
        elif mode == "between":
            start = rec + 0x70
            n = (sh["code"] - start) // 4
            ws = [sh["words"].get(start + 4 * k) for k in range(min(n, 48))]
            print(f"#{i:02d} {outcome} w32={sh['w32']} w64={sh['w64']} extra={','.join(extra)} lds={sh['lds']} "
                  f"tids={','.join(sh['tids'])} between={n} words")
            for j in range(0, len(ws), 12):
                print("     " + " ".join("--------" if w is None else f"{w:08x}" for w in ws[j:j + 12]))


if __name__ == "__main__":
    main()
