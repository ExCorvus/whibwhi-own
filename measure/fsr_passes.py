"""Repeats what FINDINGS 2026-12-02 "FSR's 'ACCC' part, its layout only" reads in the installation's upscaler
library, amd_fidelityfx_upscaler_xbox.dll: the LAYOUT of the shader containers it carries as data.

- the library carries 29 shader containers that have an 'ACCC' part (FSR 4's 27 passes, the exposure pass and the
  sharpening pass), each with the parts SFI0, ISG1, OSG1, PSV0, RTS0, HASH, ACCC;
- every 'ACCC' part starts with the tag "FSPX", the numbers 1 and 4, and its own size, and then lists four pieces
  as {number, place, size, 0}: a piece of 0x1c bytes at 0x50, a piece of 0x14 bytes at 0x70, the code at 0x100, and
  the note right after the code;
- the first small piece starts with the same word in all 29 (0x4005cf00), the word the program's own requests of
  device slot 67 start their first small piece with;
- the note starts with the header word 0x403 and its second word is its size less 20: the form of the note beside
  a calculating program that device slot 67 is handed (weave/d3d12_xs.cpp, read_note).

So the 'ACCC' part is the question of device slot 67 in one part. Only sizes, places and these marks are read. The
library's code is not read and no word of a pass's code is printed, compared or decoded.

    python measure/fsr_passes.py "<your game folder>\\amd_fidelityfx_upscaler_xbox.dll"

Reads the library read-only, in memory; nothing is written.
"""
import struct
import sys

from pe_image import Checks

if len(sys.argv) < 2:
    print(__doc__)
    sys.exit(2)
with open(sys.argv[1], "rb") as f:
    data = f.read()
c = Checks("FSR's passes: the layout of the 'ACCC' part in the installation's upscaler library")


def containers_with(tag):
    """Every 'DXBC' container in the file that has a part of this name: (its size, [(name, payload place, size)])."""
    found = []
    at = data.find(b"DXBC")
    while at >= 0:
        if at + 32 <= len(data):
            total, count = struct.unpack_from("<II", data, at + 24)
            if 32 < total < (1 << 20) and 0 < count < 32 and at + total <= len(data):
                parts = []
                for offset in struct.unpack_from("<%dI" % count, data, at + 32):
                    if offset + 8 > total:
                        parts = []
                        break
                    name = data[at + offset:at + offset + 4].decode("latin1")
                    parts.append((name, at + offset + 8, struct.unpack_from("<I", data, at + offset + 4)[0]))
                if any(name == tag for name, _place, _size in parts):
                    found.append((total, parts))
        at = data.find(b"DXBC", at + 4)
    return found


passes = containers_with("ACCC")
c.same("shader containers with an 'ACCC' part", len(passes), 29)
c.same("their parts, the same in every one", sorted({",".join(name for name, _p, _s in parts) for _t, parts in passes}),
       ["SFI0,ISG1,OSG1,PSV0,RTS0,HASH,ACCC"])

heads, lists, first_words, notes, ends = set(), set(), set(), set(), set()
for _total, parts in passes:
    place, size = next((p, s) for name, p, s in parts if name == "ACCC")
    words = struct.unpack_from("<%dI" % (size // 4), data, place)
    heads.add((words[0], words[1], words[2], words[3] == size))
    pieces = [words[4 + 4 * i:8 + 4 * i] for i in range(4)]
    code_place, code_size = pieces[2][1], pieces[2][2]
    note_place, note_size = pieces[3][1], pieces[3][2]
    lists.add((pieces[0][1], pieces[0][2], pieces[1][1], pieces[1][2], code_place, note_place == code_place + code_size,
               tuple(piece[3] for piece in pieces)))
    first_words.add(words[pieces[0][1] // 4])
    notes.add((words[note_place // 4], words[note_place // 4 + 1] == note_size - 20, (note_size - 24) % 32))
    ends.add(size - (note_place + note_size) < 16)

c.same("each part starts with 'FSPX', 1, 4 and its own size", sorted(heads), [(0x58505346, 1, 4, True)])
c.same("the four pieces: 0x1c bytes at 0x50, 0x14 bytes at 0x70, the code at 0x100, the note right after the code",
       sorted(lists), [(0x50, 0x1C, 0x70, 0x14, 0x100, True, (0, 0, 0, 0))])
c.same("the first small piece starts with the same word in every pass", sorted(first_words), [0x4005CF00])
c.same("the note starts with 0x403, its second word is its size less 20, and after 24 bytes it is whole records of 32",
       sorted(notes), [(0x403, True, 0)])
c.same("the note ends the part (less than 16 bytes after it)", sorted(ends), [True])
c.done()
