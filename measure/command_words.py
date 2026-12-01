"""Repeats what FINDINGS 2026-12-01 "three readings of the program file made repeatable" reads in the executable about
hardware command words: the program's code (.text) holds none of the words that begin the commands of AMD's public
command format (PM4, type 3) that set a shader's registers or start work - SET_SH_REG, SET_SH_REG_INDEX,
SET_CONTEXT_REG, SET_UCONFIG_REG, LOAD_SH_REG, DISPATCH_DIRECT, DISPATCH_INDIRECT, EVENT_WRITE - at any byte
position. Words of the shape of a few other command kinds appear a handful of times (NOP 62, SET_SH_REG_OFFSET 3,
DRAW_INDEX_AUTO 1, DRAW_INDEX_2 1, WRITE_DATA 1); they are counted here as they are, not read as commands. So what
the Windows console's system puts into a calculating shader's first registers (s0 to s3) is not written by the
program's own code: no rule for it can be read there.

A word counts when its two top bits are 3 (type 3), its count field is below 64, its bits 2 to 7 are zero, and its
bits 8 to 15 name the command.

    python measure/command_words.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
import numpy as np

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("hardware command words in the program's code")

va, b = exe._code()
d = (b[:-3].astype(np.uint32) | (b[1:-2].astype(np.uint32) << 8) | (b[2:-1].astype(np.uint32) << 16)
     | (b[3:].astype(np.uint32) << 24))
shape = ((d >> 30) == 3) & ((d & 0xFC) == 0) & (((d >> 16) & 0x3FFF) < 64)
command = (d >> 8) & 0xFF


def count(code):
    return int(np.count_nonzero(shape & (command == code)))


NONE = {"SET_SH_REG": 0x76, "SET_SH_REG_INDEX": 0x9B, "SET_CONTEXT_REG": 0x69, "SET_UCONFIG_REG": 0x79,
        "LOAD_SH_REG": 0x5F, "DISPATCH_DIRECT": 0x15, "DISPATCH_INDIRECT": 0x16, "EVENT_WRITE": 0x46}
c.same("words that begin register-setting and work-starting commands", {k: count(v) for k, v in NONE.items()},
       {k: 0 for k in NONE})
FEW = {"NOP": 0x10, "SET_SH_REG_OFFSET": 0x77, "DRAW_INDEX_AUTO": 0x2D, "DRAW_INDEX_2": 0x27, "WRITE_DATA": 0x37}
c.same("words of the shape of a few other command kinds", {k: count(v) for k, v in FEW.items()},
       {"NOP": 62, "SET_SH_REG_OFFSET": 3, "DRAW_INDEX_AUTO": 1, "DRAW_INDEX_2": 1, "WRITE_DATA": 1})
c.done()
