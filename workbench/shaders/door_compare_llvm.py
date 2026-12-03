"""The door's reading of each hand-made instruction beside LLVM's reading of the same words.

Run: python -I door_compare_llvm.py <door.txt> <llvm.txt> <module_xbox_ir.cpp> <report.txt>

  door.txt   written by door_compare.exe: format, opcode number, the words, the door's reader's reading.
  llvm.txt   llvm-lines.txt of door_compare_llvm_run.py: what LLVM's llvm-mc reads for each instruction, in the
             same order (llvm-mc from a build of LLVM that includes AMD's graphics chip; not in this repository).
  module_xbox_ir.cpp  the door's writer, for the opcode numbers it names.
No game data is read or written. Nothing runs on the graphics card.
"""
import re
import sys

door_txt, llvm_txt, door_src, report = sys.argv[1:5]

llvm = [l.rstrip("\n") for l in open(llvm_txt, encoding="utf-8", errors="replace")]

# The opcode numbers the door's writer names, per emit function (the same reading as door_compare.py).
src = open(door_src, encoding="utf-8").read().split("\n")
starts = [(i, m.group(1)) for i, l in enumerate(src) for m in [re.match(r"bool Door::emit_(\w+)\(", l)] if m]
ends = {n: (i, ([j for j, _ in starts if j > i] or [len(src)])[0]) for i, n in starts}
NUM = r"(0x[0-9a-fA-F]+|\d+)"
VAR = r"\b(?:op|opcode|ins\.opcode|o)"


def writer_numbers(fn):
    a, b = ends[fn]
    found = set()
    for i in range(a, b):
        l = src[i].split("//")[0]
        for m in re.finditer(r"case " + NUM + r"\s*:", l):
            found.add(int(m.group(1), 0))
        for m in re.finditer(VAR + r"\s*==\s*" + NUM, l):
            found.add(int(m.group(1), 0))
        for m in re.finditer(VAR + r"\s*>=\s*" + NUM + r"\s*&&\s*" + VAR + r"\s*<=\s*" + NUM, l):
            found.update(range(int(m.group(1), 0), int(m.group(2), 0) + 1))
    return found


WRITER = {"SOP2": "sop2", "SOP1": "sop1", "SOPC": "sopc", "SOPK": "sopk", "SOPP": "sopp", "SMEM": "smem",
          "DS": "ds", "MUBUF": "mubuf", "MTBUF": "mubuf", "MIMG": "mimg"}
writer = {f: writer_numbers(fn) for f, fn in WRITER.items()}
vop = writer_numbers("vop")


def writer_names(f, op):
    if f == "VOP2":
        return (op + 0x100) in vop
    if f == "VOP1":
        return (op + 0x180) in vop
    if f in ("VOPC", "VOP3"):
        return op in vop or (f == "VOPC")  # the compares are written by a range, not by a case each
    if f == "VOP3P":
        return None
    return op in writer.get(f, ())


def registers(text):
    """The registers a reading names, in order: s5, v6, vcc, exec ..."""
    text = re.sub(r"\[constant 0x[0-9a-f]+\]", "", text)
    out = []
    for m in re.finditer(r"\b([sv])\[(\d+):\d+\]|\b([sv])(\d+)\b|\b(vcc|exec|m0|null|scc)(?:_lo|_hi)?\b", text):
        if m.group(1):
            out.append(m.group(1) + m.group(2))
        elif m.group(3):
            out.append(m.group(3) + m.group(4))
        else:
            out.append(m.group(5))
    return out


REGISTER_FORMATS = ("SOP2", "SOP1", "SOPC", "SOPK", "VOP2", "VOP1", "VOPC", "VOP3", "VOP3P")
lines = {"length": [], "registers": [], "door writes, LLVM has no such instruction": [],
         "LLVM has it, the door's writer does not name it": []}
both = 0
for index, line in enumerate(open(door_txt, encoding="utf-8")):
    f, op, words, reading = line.rstrip("\n").split("\t")
    op = int(op)
    words = words.strip()
    parts = llvm[index].split(" ;; ")
    # Words LLVM reads only in part (one word of two is no instruction) are no instruction as a whole.
    theirs = None if ("invalid" in llvm[index]) else parts[0]
    named = writer_names(f, op)
    if theirs is not None and len(parts) > 1:
        lines["length"].append("%s 0x%03x: LLVM reads the words as more than one instruction: %s" % (f, op, llvm[index]))
        continue
    if theirs is None:
        if named:
            lines["door writes, LLVM has no such instruction"].append("%s 0x%03x (%d)" % (f, op, op))
        continue
    if named is False:
        lines["LLVM has it, the door's writer does not name it"].append("%s 0x%03x (%d): %s" % (f, op, op, theirs.split()[0]))
    both += 1
    m = re.match(r"words=(\d+) \| \S+ (?:opcode \d+|\S+)(.*?)(?: \| then: .*)?$", reading)
    if not m:
        lines["length"].append("%s 0x%03x: the door: %s; LLVM: %s" % (f, op, reading, theirs))
        continue
    if int(m.group(1)) != len(words.split()):
        lines["length"].append("%s 0x%03x: the door reads %s word(s) of the %d made: %s" % (f, op, m.group(1), len(words.split()), theirs))
    if f in REGISTER_FORMATS:
        ours = registers(m.group(2))
        # LLVM prints an operand it could not place as "/*Invalid register ...*/" after it; the register still counts.
        theirs_regs = registers(re.sub(r"/\*.*?\*/", "", theirs.split(None, 1)[1] if " " in theirs else ""))
        name = theirs.split()[0]
        # What LLVM prints and the instruction word does not hold, or holds elsewhere:
        theirs_regs = [r for r in theirs_regs if r != "vcc"]            # the lane mask register a one-word form implies
        if name.startswith("v_cmpx") and f == "VOP3":
            ours = ours[1:]                                             # the destination field is not used: EXEC
        if re.search(r"_co_|div_scale|mad_[ui]64", name) and len(theirs_regs) > 1 and f == "VOP3":
            del theirs_regs[1]                                          # the second, scalar result (word 0 bits 14..8)
        pairs = "[" in theirs                                           # 64-bit operands: a pair starts at an even register
        if pairs:
            ours = [r[0] + str(int(r[1:]) & ~1) if r[1:].isdigit() and r[0] == "s" else r for r in ours]
            theirs_regs = [r[0] + str(int(r[1:]) & ~1) if r[1:].isdigit() and r[0] == "s" else r for r in theirs_regs]
        if ours != theirs_regs:
            lines["registers"].append("%s 0x%03x: the door: %s | LLVM: %s" % (f, op, m.group(2).strip(), theirs))

out = ["The door's reading beside LLVM's (llvm-mc, gfx1030), one hand-made instruction per opcode number.",
       "instructions LLVM reads: %d" % both]
for k, v in lines.items():
    out.append("")
    out.append("== %s: %d ==" % (k, len(v)))
    out.extend(v)
open(report, "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
for k, v in lines.items():
    print(k, len(v))
print("instructions LLVM reads:", both)
