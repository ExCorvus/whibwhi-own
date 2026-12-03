# How the program's lighting passes hand over their shaders (read 2026-11-28 ~20:00, read-only, direct calls only)

Raw: light1-7.txt / light*.py in Temp\opencode. Graph: exe_programs\adj.pkl (direct calls only; calls through
tables are not in it, so "not reached" means "not by direct calls").

- fn 0xcba630 sets up the passes one after another (about 50 calls). Each pass that loads shaders hands a name to
  fn 0x1adcc20 (14 of the named passes call it right after the name; it is the effect loader).
- From the effect loader, one way: 0x1adcc20 -> 0x247b530 -> 0x247b6c0, which splits:
  - graphics programs: 0x247b6c0 -> 0x1d65750 -> 0x2476e20 -> 0x24771a0 -> job fn 0x24772f0 -> fn 0x24774c0 ->
    device slot 57 (base pipelines, at load time).
  - compute programs: 0x247b6c0 -> 0x247cfb0 -> 0xf9f650 -> fn 0x247fd30, which first calls fn 0x2480050 (device
    slot 67) and then slot 62 at 0x247fe66 (the order measured in the runs: 67, then 62).
- The effect loader does NOT reach the slot 86 way (fn 0x2479760) by direct calls. Slot 86 is reached at draw
  time: e.g. unlit_draw 0x570a160 -> 0x1d655d0 -> 0xb5a5d0 -> fn 0x2479760 -> base lookup 0x2479f40 (slot 55 from
  a base) or stream builder 0x86f090 (slot 86).
- All lighting passes (bvh_skinning, indirect_light_probes, indirect_diffuse_lighting, sr_tracing/sr_denoising,
  tiled/deferred lighting, cascades, subsurface scatter, env map, ...) load through the same effect loader:
  one path in the program. Their compute programs (the ray-test ones among them) go 67 -> 62.
- The builder library (XboxBvhBuilder.dll, the acceleration structures) is a separate way: it calls slot 62
  itself with PC DXIL (weave comment at w_device_slot62; FINDINGS 2026-11-26).

So the ways split by: who loads (the program's effect loader vs the builder library), what kind (graphics vs
compute), and when (load time: 57 / 67 first; draw time: 55 from a base, else 86). The 62 and 86 ways the weave
answers today are the fallbacks the program takes because 57 and 67 are refused.
Not read: inside 0x247b6c0, which programs of an effect go which way; whether the sr_tracing / GI compute
shaders differ inside that function.
