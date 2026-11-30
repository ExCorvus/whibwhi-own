## 2026-11-30 - the program's own root signatures in the port: the weave knew the program only when the boot tool placed it (game test {TIME}, PASS, measured)

- Port start 01:35 (by ExCorvus's hand; the shader store loaded before the program started, 8,509 records): not one of
  the program's pipelines from streams was made: "device slot 86 #32768 ... the stream's root signature was not created
  by the program's own code; 0 made, 32768 not so far". In the boot tool's runs of the same build (game test 01:31) the
  program's four root signatures were made with their parameters as register spaces, and 49,560 pipelines were made.
  Both ways ask for these pipelines from the same place in the program (image+0x2479a8d); Windows had placed the port's
  image at another address.
- Why (read in weave/d3d12_xs.cpp): device slot 16 took a root signature as the program's when the call returned to a
  place in no loaded module ("the image, placed by the weave"). That is true only when the boot tool places the image
  itself. In the port Windows loads the program as the process's own module, so every root signature of the program was
  made as a library's, without the layout the weave keeps for it, and every stream naming one was refused. The same empty
  layout also changed the sampler heap's table on the lists and the first way's roots in the port.
- Changed (at the source: how the weave knows the program): the graphics library notes the program's image when the
  program asks for its device (the allocation that holds the caller, its size from the image's header; once), and slot
  16 asks whether the call returns into that image. One line names the image's range, the caller's place in it and the
  file Windows knows there. A second reader checked the plan against the code and the logs.
- Game test {TIME} (boot tool, both starts): {IMAGE LINE}; the four root signatures made as before; {MADE}. The five
  pipelines of the measuring run refused for the same reason (seen 2026-11-29, not read) {FIVE}.
- Not seen yet: the port way. It needs a port start.
- Also in this build: the comments in weave/ and scripts/game_test.ps1 no longer point to docs/exe-map (the wrong
  place); the game test compares a run only with docs/console-libs.
- Open, ExCorvus's decision: whether the range is taken only when the image carries the program's own mark
  (__XMemAllocationHooks__, the mark the memory library already uses to know the program).
