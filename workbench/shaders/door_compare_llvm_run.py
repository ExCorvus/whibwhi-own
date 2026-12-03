"""Lets LLVM's llvm-mc read each hand-made instruction of words.txt on its own, so that each reading belongs to
exactly one instruction.

Run: python -I door_compare_llvm_run.py <llvm-mc.exe> <words.txt> <llvm-lines.txt>

Writes one line per instruction: what llvm-mc prints for it (several instructions joined by " ;; " when LLVM
reads the words as more than one), or "invalid" where it reads none. No game data, no graphics card.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

mc, words, out = sys.argv[1:4]
env = dict(os.environ, PATH=os.path.dirname(os.path.abspath(mc)) + os.pathsep + os.environ.get("PATH", ""))


def read(line):
    r = subprocess.run([mc, "--disassemble", "-triple=amdgcn", "-mcpu=gfx1030"], input=line, capture_output=True,
                       text=True, env=env)
    got = [l.strip() for l in r.stdout.split("\n") if l.strip() and not l.strip().startswith(".")]
    bad = r.stderr.count("invalid instruction encoding")
    return (" ;; ".join(got) if got else "invalid") + (" ;; +%d invalid" % bad if bad and got else "")


lines = [l.strip() for l in open(words, encoding="utf-8") if l.strip()]
with ThreadPoolExecutor(12) as pool:
    results = list(pool.map(read, lines))
open(out, "w", encoding="utf-8", newline="\n").write("\n".join(results) + "\n")
print(len(results), "instructions;", sum(r == "invalid" for r in results), "LLVM reads as none")
