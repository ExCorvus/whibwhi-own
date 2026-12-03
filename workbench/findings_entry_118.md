
## 2026-11-29 night - format 118 gets its name in the fork; the program's own compute shaders; a watched run is started by the player's own hand (game test 22:26 / 22:27)

- **The flow, written and read by a second reader before anything was built.** The program asks a depth texture
  in format 118 (16-bit depth with 8-bit stencil; 119 is its depth part read as numbers, 120 its stencil part).
  The PC's card makes that format (D16_UNORM_S8_UINT in its own list). Only the Direct3D layer in between had no
  word: vkd3d's check of format numbers accepts 0 to 115 and 130 to 191, and the Windows console's 116 to 120 fall
  into the gap. So the fork is taught the three numbers; nothing is converted; a card without the format is
  refused, with no stand-in.
- **What the second reader corrected** (read only, against the fork's source): all three rows need two planes,
  or the views 119 and 120 fail on a texture that is not marked as a depth target; the names belong into the
  fork's private header, not the public one; vkd3d picks the part a read view shows from the texture's format and
  the view's plane number, not from the view's format; the fork's list of compatible formats decides nothing here
  and is left alone; the list of depth formats asked for their copy features is decided by what the driver says.
  Not measured: the program's read-view step has two ways out (device slot 18 and device slot 70); through which
  the views of a format 118 texture come will show in the port's log.
- **Built in the vkd3d fork** (four commits on its branch, e46c32a4, 53526d8c, ba07c84f, 76457a35): names for
  118, 119 and 120; the three numbers pass the check; three rows in the depth format table (made as
  D16_UNORM_S8_UINT, aspects depth and stencil / depth / stencil, two planes, footprints of 2 and 1 bytes); the
  format added to the list asked for copy features; one line in the fork's README. No change in the weave.
- **A hand-made probe** (nothing of the program; rule 11: it shows that the word is known, not that the weave
  works with the program). The driver gives D16_UNORM_S8_UINT exactly the features of the 32-bit depth with
  stencil. Through the fork: 118, 119 and 120 are answered, 116, 117 and 121 still refused; a 1024 x 1024 texture
  of format 118 is made with and without the depth-target mark; a depth view, a read view of each part, and a
  pipeline with depth format 118 are made; cleared to (1.0, 0x5a), one triangle drawn at depth 0.5, both parts
  read back: depth 0x8000 everywhere, stencil 0x5a everywhere. The device was not lost.
- **Game test 22:26 / 22:27, both runs PASS** on the build with the fork's new library. Its runs end at the
  user-interface fault as before and do not reach the format 118 texture (no line about it, no texture refused,
  no device lost); only the port reaches it. The plain run took about 59 s to the fault instead of about 12, with
  one long loading scope: most likely vkd3d's pipeline cache made again for the changed library. Not measured.
- **The program's own compute shaders, looked up after ExCorvus's objection** ("but we solved the shaders too, we
  have also fixed stuff into dxil-spirv"; "basically we created copysign and return functions refusing LLVM, which
  was taken upstream, and you forgot to use it"). Both hold, and there are two kinds. The builder library's own PC
  compute shaders go through the dxil-spirv fork with those fixes: 53 pipelines made in tonight's test. The
  program's own compute shaders are containers holding the Windows console chip's finished code, with no LLVM
  code in them, so those fixes cannot act on them: about 2,700 are asked and none is made. The plan for them
  (entry of 2026-11-28, "plan (not a finding)": handed on unchanged, read in the dxil-spirv fork) was agreed and
  never built. docs/SEQUENCE.md said "which the weave translates; most are made" for both kinds: corrected.
- **The front.** ExCorvus: "it's not coming to the front by itself anymore, did you erase that fix?" and "we fixed
  it coming to the front by finding out a lot of the parts of the start are just hidden as a player". Looked up in
  our own notes of this afternoon: that fix was never a line of code. A start by the player's own hand is what
  Windows lets come to the front; a run started by the agent from its background shell stays behind. Tonight's
  game test was started by the agent again, and the question was answered as if it were new. Written down as a
  rule of how runs are started: a run that is watched is started by the player.
- **Not done:** the format 118 texture has not been asked for with the fork's new library by the program yet
  (the port's next start shows it). The 16 bits per pixel the program's own table gives for 118, against the 24
  the two parts take together, is an open point for the textures laid in the program's own pool; a texture the
  card holds has memory of its own.
