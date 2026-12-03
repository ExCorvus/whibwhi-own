# Night step 1 - the program's own root signatures in the port (flow first)

[a personal detail of ExCorvus's PC or day taken out]
functioning port. and i dare you to make a single mistake."

## A. What was measured (logs of 2026-11-30, read only)
- Test runs (boot tool, game test 01:31, both starts): four lines "device slot 16: the program's root signature (92 / 116 /
  1304 / 1280 bytes) made with its parameters as register spaces"; at the end "device slot 86 ... 49560 made, 4096 not so far".
- Port start 01:35 (Windows loads the program itself): NO such line; "device slot 86 #32768 ... 0x80070057: the stream's root
  signature was not created by the program's own code; 0 made, 32768 not so far" (port log line 580). Not one pipeline of the
  program's streams was made in the port.

## B. The flow, and where the weave sits
1. The program asks for its device: D3D12XboxCreateDevice (an import the weave's d3d12_xs.dll answers), from its own code.
2. The program asks for its root signatures: device slot 16 (public CreateRootSignature), from its own code. The installation's
   builder library (XboxBvhBuilder.dll) asks for its own the same way, from its code.
3. The weave (w_device_slot16, weave/d3d12_xs.cpp 7067-7115) decides whose request it is:
   - the program's: program_layout_signature rewrites it (its parameters as register spaces, the way the weave's translator
     writes the program's shaders), and the wrapper keeps the layout (layout_shape ...);
   - a library's: made as given (the builder's PC shaders already use the public naming).
4. vkd3d (the fork) makes the PC root signature; the driver is not involved yet.
5. The program asks for pipelines from streams: device slot 86 (w_device_stream_pipeline). bindings_against_signature
   (7575-7583) refuses a stream whose root signature has no kept layout: "was not created by the program's own code".

## C. The cause (CODE, 7073-7076)
- Step 3 decides "the program" by: the return address lies in NO loaded module (GetModuleHandleExA FROM_ADDRESS fails). The
  comment says why: "the image, placed by the weave". True only when the boot tool places the image itself. In the port Windows
  loads the program as the process's own module, so the test finds a module and answers "a library": every root signature of
  the program is made as given, no layout is kept, and every stream pipeline is refused at step 5.
- No other decision in the weave uses this test (searched: the other GetModuleHandleEx calls find the weave's own files or
  name a caller in a log line only).

## D. The change (at the source: how the weave knows the program)
- The program names itself at step 1: the call to D3D12XboxCreateDevice comes from its own code in both ways. At that call the
  weave notes the program's image: the allocation base of the return address (VirtualQuery), and the image's size from the PE
  header at that base (SizeOfImage). Measured in code: the boot tool places the whole image with one VirtualAlloc and its
  headers at the base (loader.cpp 436-456); Windows does the same for its own module.
- Step 3 then asks: does the return address lie inside the program's image? Yes = the program's; no = a library's. The same
  answer in both ways. If the image is not known (no device yet), the request is a library's, and one log line says so.
- One log line at the device's creation names the image's range (so a run shows which range was taken).
- Nothing else changes: the program's blobs, the rewrite, the builder's path, and the refusal at step 5 stay as they are.

## E. Also in this build (comments and the game test's reading only, no behaviour)
- The comments in weave/ that point to the deleted pages (d3d12_xs.cpp, shader_container.cpp/.hpp, shader_program.hpp,
  shader_pc.hpp, tools/boot_image.cpp, tests/test_shader_container.cpp) lose the pointer; what they say stays.
- scripts/game_test.ps1 reads only docs/console-libs for its map comparison (docs/exe-map is the wrong place).

## F. How it is checked
- weave\build.cmd: the 27 sample tests.
- The game test (boot tool, two starts): it must show the same as before: the four "made with its parameters as register
  spaces" lines and 49,560 pipelines made; the new line names the image range at 0x140000000.
- The port way can only be seen in a port start (ExCorvus's hand, in the morning): the four lines and pipelines made there.
