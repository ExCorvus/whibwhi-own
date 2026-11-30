# CONTROL Resonant (Steam, Windows-native) - first read for weave-like signs (2026-11-28, read-only)

File: CONTROLResonant.exe, 99.5 MB, 7 sections (.text 61.6 MB), 52 libraries / 1,054 imported functions
(raw: c1_overview.txt, c2_marks.txt, c3_context.txt). Nothing was started; nothing written to the game folder.

## Signs of one fabric with Windows (measured in the file)
- The program names its own graphics runtime to Windows: it exports D3D12SDKVersion and D3D12SDKPath (the
  Agility SDK way: Windows' d3d12.dll loads the D3D12Core.dll the program brings, from its own folder;
  D3D12Core.dll, 5.0 MB, is in the folder). So on the PC, too, the graphics runtime version is chosen by the
  program and woven in by Windows.
- It exports AmdPowerXpressRequestHighPerformance and NvOptimusEnablement: it asks the drivers for the strong GPU.
- It does NOT import d3d12.dll or dxgi.dll directly: D3D12CreateDevice, CreateDXGIFactory1,
  D3D12SerializeRootSignature, D3D12GetDebugInterface come from sl.interposer.dll (NVIDIA Streamline), a layer
  that hands D3D12 back to the program.
- Input: GameInput.dll is loaded at run time (strings "GameInput.dll", "GameInputCreate"; input types
  GamepadType::GDK / GamepadType::SCE) - the same Microsoft library as on the Windows console; XInput 1.4 also.
- Same middleware across platforms: Wwise (with a GameInput rumble sink), Bink, PhysX, FidelityFX, Coherent UI
  (cohtml, a HTML UI - like the other program's Flash-based UI).
- The engine (Northlight) builds shaders for three targets: "Engine Shaders:PC / PS5 / Scarlett"; audio names
  "PS5", "XboxSeriesX".
- No strings for a watchdog, hang detector, heartbeat or frame limiter (count 0); "VSync" 17 - not read further.

## Things in this installation that are not the program's (for ExCorvus to know)
- dxgi.dll (25 MB) in the game folder, and folders OptiScaler, D3D12_Optiscaler, reshade, dxvk, AMDNR-*, FSR4Fast:
  add-ons placed beside the program; Windows loads a dxgi.dll from the program's folder before its own. Not read.

## Next (when no game test runs)
- Who picks the memory of descriptor heaps (CreateDescriptorHeap: 1 string; callers), threads (CreateThread,
  SetThreadPriority, SetThreadAffinityMask), the frame loop and its waits (Sleep, WaitForSingleObject,
  QueryPerformanceCounter callers), and whether a watchdog exists without a name.

## Second read, 2026-11-30 evening (ExCorvus: "a few days ago, you checked control resonant for weaveiness. i am sure if you check it today, you will notice it is absolutely woven in. the console ports already included WITH ps5")
Read-only again; nothing started, nothing written to the game folder. The program file is the same as on 11-28
(99,470,256 bytes, dated 2026-10-21). Script: scan_today.py (counts of platform words in the program file, ASCII
and UTF-16, with short contexts; raw output c4_today.txt, not committed).
- The program file names every platform side by side:
  - the platforms "generic | pc | prospero | scarlett | all" ("prospero" is the PS5's public code name);
  - hardware presets "trinity" (the PS5 Pro's public code name), "scarlett-anaconda" (Xbox Series X),
    "scarlett-lockhart" (Xbox Series S), "handheld", then "low / medium / high / ultra" and "console-quality /
    console-balanced / console-performance" (the consoles' own modes as presets), and an "rt-preset" named "console";
  - switches per platform for the same render features: "Platform:all / ps5 / xbscarlett / pc - Use SSAO", the
    same for SSR, SDFR, Bloom, SSSBlur;
  - shader builds "Engine Shaders: PC / PS5 / Scarlett", and the list "scarlett, pc_dx12, ps5".
- The PS5's own pieces are in the PC program: PlayGo, the PS5's install-while-playing system, 40 times
  ("PlayGoDatabaseComponent", "includeInPlaygo", "initialBundles", a loading state "playgo", the interface values
  "ui/playgo/done, fill, current_size, total_size, h_estimate, min_estimate"); Sony's pad library on the PC
  ("libScePad_static ... for PlayStation controller support", "DualSense Controller (User %d) (ScePad Haptics)").
- The Windows console's pieces too: input types "GamepadType::GDK" and "GamepadType::SCE", GameInput, the interface
  flags "ui/platform/is-ms, is-sony, is-console, is-desktop, is-gdk", player ids "xbox|{} psn|{} epic|{}".
- The PC shader folder (data\shaders\build\pc_dx12, 141 effect files) holds "rt_reflection_ps5" beside
  "rt_reflection_compute": the PS5's reflection technique, built for the PC's DirectX 12.
- The data packs are in a folder named "pc" (data_pack2\pc).
So: the PC program is one program with its console ports inside it, the PS5's included; which platform it is
decides at run time. In the 11-28 words above this was "the same middleware across platforms"; read with
today's picture, it is one program woven for every platform. Not read further (no code followed).
