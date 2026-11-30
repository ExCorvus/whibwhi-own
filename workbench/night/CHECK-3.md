# Check 3 - second reader on FLOW-3-VIEWS-BY-ADDRESS.md (read only)

Read: the plan; weave/d3d12_xs.cpp; the vkd3d fork (resource.c, utils.c, vkd3d_private.h, device.c); port logs 01:35 and
03:59; game-test boot runs 03:53 (run-20261130-035311, -035333); FINDINGS (Current state, 2026-11-29 "what the kinds
really are", 2026-11-30 entries); SEQUENCE beats 3-5. Nothing run, nothing changed apart from this page.

## 1. Section A
- **Right: line 571 names the address placed at line 567.** MEASURED, port 01:35 lines 567-571: slot 133 places 1280 x 720,
  format 42, flags 0x300004, first layout 3 (= "writable") at 0x2936b010000, and a PC texture of its own is made. Then slot 10
  is called, and view 23 asks for exactly 0x2936b010000 in format 67 and copies it ("all zero now"). The same pattern is in
  port 03:59 (lines 568-575) and boot 03:53 (035311 line 748/753; 035333 line 1387/1411).
- **The second 1280 x 720 view** (view 24, an address 0x390000 bytes higher) is very probably the second texture of the
  same kind. 0x390000 is the 3,686,400 bytes rounded up to 64 KiB. Its slot-133 line is not printed because slot 133 prints
  only its first 8 calls and one line per reason and format. INFERENCE.
- **The counts in A are too low.** "40 views, 14 zero" is the count at 64 views asked. MEASURED: at 512 views asked, both
  port starts say "108 were views of textures the image made itself (105 PC textures, 52 of them all zero)" (03:59
  line 1214; 01:35 line 1093). Only the first 40 are listed one by one, so we do not know which of the 52 they are.
- **What can be counted:** a block A built from GetDesc carries the weave's numbers, layout 0x0 and flags 0x0. In the
  boot measuring run, which covers about 290 views, exactly one kind has that mark: the 1280 x 720 one, asked twice
  (035333 line 1412, and kind 11 at line 4932). MEASURED.
- **A second case the plan misses.** The 128 x 72 texture with 7 levels, format 41 (MEASURED):
  - The program asks the layout library for it (035311 line 797).
  - Slot 133 places it at 0x1ee98e4b000 with no drawing marks, as a PC texture of its own (line 802).
  - The view by address of that same address copies it, "all zero now" (line 823).
  - It is asked six times in all (kind 13, 035333 line 4927). It carries the program's own description (layout 0x100), so
    the GetDesc mark misses it.
  - The record (FINDINGS 4050) calls it "an empty canvas the program fills later". Who fills it is not shown: no
    layout-library copy into it is logged.
- **The record already has it.** FINDINGS 4626-4630 notes this case. It also notes that GetDesc gives layout 0 instead of
  the program's 0x102. That 0 is the reason own_rows takes the texture for "rows" (d3d12_xs.cpp 11106).

## 2. Where the lookup goes and what it reuses (CODE)
- **Where:** in `file_textures::answer` (d3d12_xs.cpp 11268), after `on()` and the reads of block A and block B, and after
  `g_lock` and `asked` are taken. It goes BEFORE the page-record check at 11303. So it comes before both own_rows (11304)
  and the archive path. That keeps the switch WHIWHI_FILE_TEXTURES=0 working and keeps the counts whole.
- **How the existing answers write the view:** both do the same three things (11251-11253 and 11468-11470):
  - `handle_to_pc(destination, false)`, which turns the program's handle into the PC handle (1637);
  - `CreateShaderResourceView` on the PC device;
  - `speak_slots(destination, 1, 70)` (1893).
- **What `speak_slots` does:** for a heap that is one memory it does nothing (pc_base == title, 1913). For a heap held twice
  it copies the PC heap's bytes back into the program's memory. Its destructor also notes the place for the writers
  ledger.
- **Slot 18 does exactly the same** (cpu_handle_thunk 2321-2332), plus `tell_shown_resource` when measuring.
- **The new answer should reuse these three lines unchanged.** It makes the view with the program's own view description
  from block B (its first 0x28 bytes, already copied at 11285). It is counted in `g_answered`, plus a new count of its
  own. When measuring it can also tell the writers ledger what it showed, as slot 18 does.

## 3. Format (CODE, the fork)
- **A texture that is not drawn as a target is already fully castable.** resource.c 787-788: when a texture is neither a
  render target nor a depth target, compression is switched off. Then 806-838 always set MUTABLE_FORMAT and clear the
  format list. So in Vulkan the texture can be viewed in any format of the same size class. The 1280 x 720 texture is
  marked writable only (public flags 0x4: `public_resource_flags` 11670 keeps 0x1FF). So format 42 viewed as format 67
  needs no castable list. Both are 32-bit colour formats.
- **Why the view is then allowed:**
  - the view gets the view's own format (vkd3d_private.h 6756-6760; resource.c 5856);
  - its usage is narrowed to the view's own use (5956-5958);
  - EXTENDED_USAGE is added when the base format needs it (1070-1072).
  - Under Vulkan's rules this is sound: a mutable image without a list takes any format of the same compatibility
    class. INFERENCE from the spec, not measured.
- **A render target without a list** gets only its family (the format table in utils.c, 399-436), so it cannot be viewed
  in another family.
- **A castable list:**
  - it is checked first: same byte size, no plain format into a block format (3188-3287);
  - then 320-379 apply;
  - when the list FILLS UP (10 formats), the fork already clears it and makes the texture plain mutable (374-376: "Too
    many formats to expect compression, just use plain mutable"). The warning in utils.c 609 comes before that.
- **So option (2) is already what the fork does. No change to the fork is needed.** The plan's premise in C, "beyond 10
  the format is left out", is wrong for castable lists.
- **What a full castable list would cost:** it would affect only the textures the weave hands a list to. For render
  targets it removes the compression list, which is a speed cost, not a wrong answer.
- **The other public way:** the PC offers no other public "any format of the same size" for a texture. The castable list
  of CreateCommittedResource3 is the public way (RelaxedFormatCastingSupported = TRUE, device.c 9558). A typeless base
  format gives only its own family. The weave uses the vkd3d-built d3d12.dll (BUILD-AND-RUN 205), so no Windows runtime
  checks the list in front of the fork.
- **Option (3) as written would refuse the one measured case,** because 42 and 67 are of different families. The
  family check in own_rows compares the view with block A, which the program has already switched to 67 (11126). It does
  not compare with the placed texture.

## 4. Dimension, levels, slices (MEASURED in logs)
- **Asked by address of a placed texture:** only two kinds, and both fit:
  - a 2D view (dimension 4) of a 2D texture with 1 level (1280 x 720);
  - a 2D view of a 2D texture with 7 levels (128 x 72).
- **Placed, but not seen asked by address:** volumes (33^3, 64^3, 8 x 8 x 40), stacks (the 768 x 768 x 6 depth texture),
  and textures with levels. Their views come through slot 18 or are not seen.
- **The fit table to reuse** is own_rows 11120-11122. It must be checked against the PC texture's own description, not
  block A. Points to keep:
  - a cube view needs the PC texture made cube-compatible; the fork does that only when the texture is square with 6 or
    more slices (resource.c 874-877);
  - the view's first level and its number of levels must lie within the PC texture's levels.

## 5. Lifetime and threads (CODE)
- **Where wraps are destroyed:** `w_release` (1353). When the count reaches 0 it calls `unregister_wrap`, then releases the
  PC object (1369-1371), then deletes the wrap. The entry must be removed there, under the list's own lock, before the PC
  Release. Only textures go in, not buffers (buffers also carry `title_address`).
- **The lookup** should hold a reference on the PC resource from the list lock until `CreateShaderResourceView` returns.
  Slot 133 and slot 70 come on different threads.
- **Several textures can be placed at one address (MEASURED).** Port 03:59 lines 1129-1136: one 8 MiB slot is described
  three ways (SEQUENCE beat 5). So one address can hold several live textures. The view takes the newest one that fits
  block A and the view (dimension, size, levels, slices), and refuses by name when none fits.

## 6. Source or stack; what the record says about the empty frame
- **The change is at the source for the view.** On the Windows console a view is an address, and on the PC the only thing
  holding those pixels is the texture made at slot 133. The split itself stays upstream: the PC texture of its own is not
  the program's memory, so CPU writes to that address and the aliases above are still not one memory. For the textures
  in rows it is a gain: naming them makes one memory, where today the bytes are copied at the moment of the view.
- **Missing from the plan:**
  - the 128 x 72 case;
  - the real counts (108 / 52);
  - several textures at one address;
  - that the fork already allows the cast;
  - the GetDesc layout-0 answer, which stays the weave's own answer (FINDINGS 4628).
  - SEQUENCE beat 4 must change in the same commit.
- **Something else empties the frame, and the plan should not promise "fewer all zero = picture".** MEASURED:
  - the 1280 x 720 texture is placed writable, in the writable layout (line 567: flags ...4, first layout 3), so its
    writer is a shader writing through a writable view (INFERENCE: compute);
  - in port 03:59 "a dispatch asked with no pipeline state set - NOT DRAWN" climbs through 8192 (lines 1044-1369);
  - the program's own compute shaders are "not covered yet" (line 384; SEQUENCE beat 3; FINDINGS Current state);
  - Current state also says that in the boot runs every picture is black, and that is what the program draws there.
- **So:** after this step the view will name the right texture, but most likely nothing has written into it yet. The
  empty first frame is better explained by beat 3 (the program's compute shaders not made, their dispatches not done)
  than by these few dozen views. That fits ExCorvus's "made by thousands of tiny shaders".

**Verdict: GO WITH CHANGES.**
1. No fork change and no castable list in this step. Allow the format by the PC texture's own flags:
   - not a target: any colour format of the same byte size that is not a block format;
   - a render target: its family only;
   - a depth texture: the depth texture's read formats.
   Anything else is refused by name and counted.
2. The list keeps every live placed texture per address. It picks the one whose description fits; none fits means
   refused by name.
3. Remove entries in `w_release`, under the list's lock. Take a reference around the view. Textures only.
4. Reuse `handle_to_pc` + `CreateShaderResourceView` + `speak_slots(destination, 1, 70)`, inside `answer` before the
   page-record check. Add a count of "views by address that named a placed texture", plus one line per kind, so the
   missing number gets measured.
5. Correct the counts in A. Add the 128 x 72 case (who fills it is not known). Update SEQUENCE beat 4. State in E that
   compute dispatches are NOT DRAWN, so no picture is to be expected from this step alone.
