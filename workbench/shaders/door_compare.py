"""The door's instruction table laid beside Mesa's public table for the same chip generation.

Run: python -I door_compare.py <aco_opcodes.py of Mesa> <module_xbox_ir.cpp of the door> <door.txt> <report.txt>

  aco_opcodes.py     Mesa's public opcode table (src/amd/compiler/aco_opcodes.py), fetched by the user; not in
                     this repository. Its gfx10 column is the chip generation of the Windows console.
  module_xbox_ir.cpp the door's writer (the fork dxil-spirv-xbox, bc/module_xbox_ir.cpp).
  door.txt           written by door_compare.exe: one hand-made instruction per opcode number, as the door's
                     reader reads it.
No game data is read or written. Nothing runs on the graphics card.
"""
import contextlib
import io
import re
import runpy
import sys

mesa_path, door_src, door_txt, report = sys.argv[1:5]
with contextlib.redirect_stdout(io.StringIO()):
    ns = runpy.run_path(mesa_path, run_name="aco_table")
Format = ns["Format"]

FMT = {"SOP1": "SOP1", "SOP2": "SOP2", "SOPK": "SOPK", "SOPP": "SOPP", "SOPC": "SOPC", "SMEM": "SMEM",
       "DS": "DS", "MTBUF": "MTBUF", "MUBUF": "MUBUF", "MIMG": "MIMG", "FLAT": "FLAT", "GLOBAL": "FLAT",
       "SCRATCH": "FLAT", "VOP1": "VOP1", "VOP2": "VOP2", "VOPC": "VOPC", "VOP3": "VOP3", "VOPP": "VOP3P",
       "VINTRP": "VINTRP"}


def types(items):
    out = []
    for i in items:
        fixed = getattr(i, "fixed_reg", None)
        out.append(str(fixed) if fixed else "%s%s" % (getattr(i, "base_type", "?"), getattr(i, "bit_size", "")))
    return ",".join(out)


mesa = {}  # (format, opcode) -> list of names
for name, ins in ns["instructions"].items():
    f = FMT.get(Format(ins.format).name)
    number = ins.op.gfx10
    if f is None or number is None or number < 0:
        continue
    text = "%s  [writes %s; reads %s]" % (name, types(ins.definitions) or "-", types(ins.operands) or "-")
    mesa.setdefault((f, number), []).append(text)
    # The two-word forms on this generation: a compare keeps its number, a two-source instruction is its
    # number + 0x100, a one-source instruction its number + 0x180.
    if f == "VOPC":
        mesa.setdefault(("VOP3", number), []).append(text)
    if f == "VOP2":
        mesa.setdefault(("VOP3", number + 0x100), []).append(text)
    if f == "VOP1":
        mesa.setdefault(("VOP3", number + 0x180), []).append(text)

# The door's reader.
reader = {}
for line in open(door_txt, encoding="utf-8"):
    f, op, words, reading = line.rstrip("\n").split("\t")
    reader[(f, int(op))] = reading

# The door's writer: the numbers each emit function names, with the line that names them.
src = open(door_src, encoding="utf-8").read().split("\n")
starts = [(i, m.group(1)) for i, l in enumerate(src) for m in [re.match(r"bool Door::emit_(\w+)\(", l)] if m]
ends = {n: (i, ([j for j, _ in starts if j > i] or [len(src)])[0]) for i, n in starts}
WRITER = {"SOP2": "sop2", "SOP1": "sop1", "SOPC": "sopc", "SOPK": "sopk", "SOPP": "sopp", "SMEM": "smem",
          "VOP3": "vop", "DS": "ds", "MUBUF": "mubuf", "MIMG": "mimg"}
NUM = r"(0x[0-9a-fA-F]+|\d+)"
VAR = r"\b(?:op|opcode|ins\.opcode|o)"


def writer_numbers(fn):
    a, b = ends[fn]
    found = {}
    for i in range(a, b):
        l = src[i]
        if "//" in l:
            l = l[:l.index("//")]
        for m in re.finditer(r"case " + NUM + r"\s*:", l):
            found.setdefault(int(m.group(1), 0), i)
        for m in re.finditer(VAR + r"\s*==\s*" + NUM, l):
            found.setdefault(int(m.group(1), 0), i)
        for m in re.finditer(VAR + r"\s*>=\s*" + NUM + r"\s*&&\s*" + VAR + r"\s*<=\s*" + NUM, l):
            for v in range(int(m.group(1), 0), int(m.group(2), 0) + 1):
                found.setdefault(v, i)
    return found


ONLY_LABELS = re.compile(r"(case (0x[0-9a-fA-F]+|\d+)\s*:\s*)+")


def body(i):
    """The line that names the number and what follows it up to the first statement."""
    text = src[i].strip()
    j = i
    while ONLY_LABELS.fullmatch(src[j].split("//")[0].strip()) and j + 1 < len(src) and j < i + 12:
        j += 1
        text += " | " + src[j].strip()
    return text[:230]


out = []
count = {"both": 0, "door only": 0, "mesa only": 0}
for f, fn in WRITER.items():
    w = writer_numbers(fn)
    out.append("")
    out.append("== %s (the door's emit_%s) ==" % (f, fn))
    for op in sorted(set(w) | {o for (ff, o) in mesa if ff == f}):
        names = mesa.get((f, op))
        kind = "both" if (op in w and names) else ("door only" if op in w else "mesa only")
        count[kind] += 1
        out.append("%-9s %s 0x%03x (%d)" % (kind.upper(), f, op, op))
        for n in names or ["(Mesa's table lists no instruction with this number on this generation)"]:
            out.append("      mesa: " + n)
        if op in w:
            out.append("      door line %d: %s" % (w[op] + 1, body(w[op])))

# The reader beside the table: an opcode number the reader reads that the table does not list, and the reverse.
out.append("")
out.append("== the door's reader, opcode numbers by format ==")
unlisted = {}
for (f, op), reading in sorted(reader.items()):
    listed = (f, op) in mesa
    read = not reading.startswith("not read")
    if f == "VINTRP":
        continue
    if read and not listed:
        unlisted[f] = unlisted.get(f, 0) + 1
    if listed and not read:
        out.append("LISTED, NOT READ %s 0x%03x: %s" % (f, op, "; ".join(mesa[(f, op)])))
for f, n in unlisted.items():
    out.append("%s: the reader reads %d opcode numbers Mesa's table does not list on this generation" % (f, n))

head = ["The door's instruction table beside Mesa's public table (gfx10 column).",
        "writer: %d numbers in both, %d only in the door, %d only in Mesa's table"
        % (count["both"], count["door only"], count["mesa only"])]
open(report, "w", encoding="utf-8", newline="\n").write("\n".join(head + out) + "\n")
print(head[1])
