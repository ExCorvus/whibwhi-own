# Kickoff: every answer that is not "ok", in the order the program meets it (run 21:38, before the fault)

Raw grouped list: kickoff_nos.txt (line numbers of run-20261128-213803\run.err; fault at line 4030).

1. line 160  XNetworking pair held (E_NOINTERFACE) - ExCorvus's rule 3 hold.
2. line 236/237  command list slots not provided (first lists).
3. line 490  XGSuggestSwizzleMode refused x10 - the texture layout library says "no" (mode numbering).
4. line 494  device: a texture view (block A) not answered x4 (console texture layout).
5. line 501  storage queue method +0x30 not recognised x6.
6. line 535 / 684  device method slots not provided.
7. line 617/621  slot 62 program compute shader not compiled.
8. line 1103-1488  command list slots not provided (44,47,48,70..75,126,131,132,142,146 family).
9. line 1458  Map of a texture the image placed refused x2.
10. line 2211/2220  getaddrinfo, HCInitialize refused (online, rule 3 - stays).
11. line 2318  xg texture object +0x50 not provided.

Harness on the program's clock (ExCorvus 21:45 "the test script might introduce delay too"): measurement-only hooks
inside d3d12_xs.cpp run on the program's own threads at each pipeline request and take shared locks:
lighting_map (stack walk + one mutex), code_place (VirtualQuery + mutex), note_compiled_pairs (instruction walk),
compiled_match (hash + lock), flow (buckets/order), listen (heap diff at each submission beat), compare_heaps,
frame ledger. boot_image polls every 50 ms from its own thread (reads only). Log lines: fprintf+fflush to file.

## 22:20 the two refused Map calls (run 22:16, read in exe: map_read.txt)
- fn 0x5121690 = the program's own "open a texture for the CPU" (8+ callers). Without a D3D12 resource it takes the
  CPU address directly (console way). For one kind (flags&0x1f80==0x980) it lays out the rows itself with fn 0x5121980
  and calls ID3D12Resource::Map (+0x40); on failure it returns false quietly (no retry).
- The two textures: 2048x2048 and 1024x1024, 1 mip, format 65 (A8_UNORM, one channel), placed in the program's memory;
  Map range 0..0 = the CPU will NOT read, it will WRITE. Inference (not measured): one-channel atlases such as the
  user interface's glyph/font cache. Weave answer today: refused (E_NOTIMPL) because the pixels live in vkd3d's memory.
