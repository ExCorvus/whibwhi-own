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
