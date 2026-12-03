# TMAP: Map refused for a texture whose pixels are not in the program's memory

Kind: refusal (and the place where the port's run ends right after)

## 1. The log line
Port 01:35, line 1117 (MEASURED):
"[d3d12_xs] resource: Map asked for the texture the image placed at 0x293dabdf000 (subresource 0, range 0..0, returns to
00007FF622D71894; the texture: dimension 3, 256 x 1 x 1, 1 mips, format 2, flags 0x0) - its pixels are not in memory the
image can read; refused"
The very next line, 1118, is the access fault at 14.708 s on thread 8948 (MEASURED).

## 2. How often, in which runs
Port 1. Boot1 0, boot2 0 (MEASURED, INVENTORY.md). The boot runs end earlier, at the user-interface fault image+0x161b994
(13.9 s and 32.6 s), so they never reach this place (MEASURED: their last lines).

## 3. What the program asks
ID3D12Resource::Map on a texture it placed itself at 0x293dabdf000: subresource 0, read range 0..0 (public meaning: "I will
not read, I will write"), and a place for the pointer to the pixels (MEASURED, log + program file: the call goes through the
object's method table at +0x40, which is Map in the public order). The texture: 256 x 1, one level, format 2 =
R32G32B32A32_FLOAT, four 32-bit floats per pixel, 4,096 bytes, no flags (MEASURED, log).

## 4. Where it asks from
Return address image+0x5121894, in the program's function 0x5121690-0x5121973 (MEASURED, bin\TMAP.txt). The record already
names this function: "the program's own texture-open function (fn 0x5121690)" (RECORD, FINDINGS.md 3349). It has four ways,
chosen by bits of the program's own texture header: two use an address directly with no Map at all, one calls Map on the
whole resource, and the one taken here first lets fn 0x5121980 work out the rows (the record: through the texture layout
library, FINDINGS.md 3349-3350) and then calls Map with that range (MEASURED, program file).
It is reached from several functions (fn 0x4f4210, 0x51aab0, 0x7063a0, 0xa05ce0, 0xb96f50, 0x13363b0). In this run the one
that matters is most likely fn 0x13363b0: it is a method of the program's own objects (its address is in a method table at
.rdata 0x6597c00, entry +0x28; nothing calls it directly) (MEASURED). Which caller ran here is not in the log (see 12).

## 5. What the program does with the answer
- It hands the result to its own result check fn 0x4e9b660, which only reacts to the public "device removed / hung / reset /
  driver internal error" codes (it then calls fn 0x2474500). 0x80004001 is none of them, so nothing happens there (MEASURED).
- A negative result: the texture-open function returns "false" without writing anything (MEASURED).
- fn 0x13363b0 checks that "false" and returns 0 itself (MEASURED). So the program does check the refusal and carries on.
- The fault on the next line is in another function, fn 0x1335a20 (called from fn 0x186170): a call through the method table
  of the object it was given. At the start of that same function, the same object's table was used without a fault, and at
  the fault its first bytes are the floats 1.0, 1.0, 1.0, 0.0 (MEASURED: program file + the fault report's registers).
  So the object's memory was overwritten with what look like colours WHILE that function ran (INFERENCE from those two
  measured facts). Whether that is linked to the refused Map is not shown: the texture is at 0x293dabdf000, the overwritten
  object at 0x29409338440 (MEASURED, different places). Both happen on the same thread or in the same moment is not known.

## 6. The Windows twin
ID3D12Resource::Map. Windows' own D3D12 maps a texture only if it lives in memory the CPU can reach (an upload/readback or
custom heap); for a texture placed in a heap of such memory it gives a pointer (public documentation; INFERENCE as to what it
would do with this exact texture). On the Windows console there is one memory: the texture IS the program's bytes at the
address it chose, so a pointer to them is the answer it expects (RECORD, AGENTS/ExCorvus's "one memory").

## 7. What the weave answers, and where
weave\d3d12_xs.cpp 11857-11882, w_resource_map (CODE): if the resource lies over the program's memory, the pointer is the
program's own address (success). If it is a texture the program placed at an address but it is NOT over that memory, the
line above is written (first 8 times), the pointer is set to null and the answer is 0x80004001 (E_NOTIMPL). Otherwise the PC
device's own Map.

## 8. Why
The comment at 11852-11856 (CODE): "A texture the image placed at an address is refused here: its pixels are in the PC
device's memory in the device's own layout, and the rows the image would expect at the pointer are not there." That is true:
for this texture the weave made a PC texture of its own (a copy that is not the program's bytes).

## 9. Is there a fix already?  YES, built, but a gate keeps this texture out
- The fix: texture_in_program_memory, d3d12_xs.cpp 9858 (CODE). A texture the program writes in rows is made to lie IN the
  program's memory through the fork's vkd3d_xbox_texture_on_memory; then over_image_memory is set (9916) and Map answers the
  program's own address (11858-11862). It works for the intro video's layers: line 594 of this run, "the texture at
  0x29371d00000 (2048 x 2048, format 65) lies in the program's memory" (MEASURED).
- The gate: line 9864-9867 refuses anything for which row_texture_pixel_bytes (9820-9832) gives 0. That table knows only
  1-, 2- and 4-byte formats. Format 2 (16 bytes a pixel) gives 0, so the function returns S_FALSE WITHOUT a line in the log,
  a PC texture of its own is made, and Map is refused later (CODE). Every other condition of the gate holds for this
  texture: two-dimensional, one level, one slice, one sample, no drawing flags, 4,096 bytes a row (a multiple of 256), and the
  address is on a 4 KiB boundary (MEASURED from the log values against CODE 9864-9878).
- Not measured: whether the fork's call and the driver take a texture in rows of a 16-byte format.

## 10. What the record says
FINDINGS.md 23 (Current state) and 4422-4426, 4516-4517: the stop after the refused Map, "Why the weave's row-texture path did
not take this one: not read yet" (RECORD). FINDINGS.md 3346-3350: the earlier refused Maps were the video layers (format 65),
which the row path now takes (RECORD; that entry leans on what the textures were described as - see the brief's warning).

## 11. Port only?
Yes, but only because the boot runs stop earlier at image+0x161b994 (MEASURED). Nothing in this refusal depends on the way of
starting: the gate and the Map answer are the same code in both (CODE).

## 12. Data points still missing
- When and from where the program created this texture: the "stands for" line is printed only for the first few textures,
  and this one is past that count (MEASURED: no other line names 0x293dabdf000). A creation line with its return address
  would give it.
- Which of the six callers of the texture-open function ran, and on which thread: the Map line carries a return address but
  no caller and no thread.
- Who wrote the floats over the object at 0x29409338440 during fn 0x1335a20.

## 13. At the source, or stacked?
STACKED. The refusal sits at Map, two steps after the source. The source is the moment the program places the texture at
its address (device slot 133): there the weave's default is still "a real PC texture stands for the one the image placed"
(a copy, d3d12_xs.cpp 9808-9818 and 10005), and "the texture lies in the program's memory" is an exception laid on top of
that default, with a list of the formats seen so far. A texture outside the list drops into the copy without a word, and
the error shows only later, at Map. At the source the default would be: a texture the program places in its memory lies
there (one memory), and where the fork or the driver cannot take one, that is said at that place (INFERENCE, the
direction ExCorvus confirmed; nothing built).
