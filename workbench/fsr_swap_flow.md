# Flow: swapping the program's FidelityFX library for the PC's (written 2026-11-28 ~20:20, for ExCorvus to check)

ExCorvus 20:15: "we don't need to dig into the AI code, we basically need to just 'swap' the fsr file or so".

## Measured
- The exe imports from amd_fidelityfx_loader_xbox.dll exactly: ffxCreateContext, ffxDestroyContext, ffxDispatch,
  ffxQuery. The installation's loader exports those + ffxConfigure; it loads amd_fidelityfx_upscaler_xbox.dll
  (FSR 4 only) and names amd_fidelityfx_framegeneration_xbox.dll (not installed).
- Windows on this PC has the PC twin from the AMD driver: C:\Windows\System32\amd_fidelityfx_dx12.dll
  (1.0.1.39157; the active driver package u0206168 also carries it next to amdxcffx64.dll 2.4.0.4541, the
  driver's FSR 4 provider). Its exports are the same five names.
- Same pattern as GameInput (GameInput.dll -> GameInputRedist.dll, 2026-11-27).

## The flow
1. The program calls ffxCreateContext / ffxQuery / ffxDispatch / ffxDestroyContext with its descriptions.
2. The weave (host_libraries) answers the import amd_fidelityfx_loader_xbox.dll with Windows' amd_fidelityfx_dx12.dll.
3. What the PC library needs that the program's descriptions carry as console objects: the Direct3D device, the
   command list, the resources. The program holds the weave's wrapped (console-shaped) objects; the PC library
   calls PC methods on them. So between 1 and 2 the weave must hand over the PC objects behind them (the same
   unwrapping it does for every other call). Without that the PC library would call wrong methods.
4. The PC library runs FSR on vkd3d's device; what comes back are FidelityFX return codes and the upscaled picture
   in the program's own output resource.

## Open, to measure before building (step 0, observer only)
- Which description types (the FidelityFX header type numbers) the program passes, and whether the PC library
  knows them all (the console backend type may differ from the PC's D3D12 backend type).
- Whether the program creates an FSR context at all in our runs (frames are still empty).
- Whether the driver's FSR 4 provider works on vkd3d's device (it is made for AMD's own D3D12 driver); if not, the
  PC library chooses its other upscaler. Not known.

## Rules
- Installation folder untouched; the PC file comes from Windows (System32), not copied into the repo.
- No third-party code in the repo (rule 8): the PC library is AMD's, on the user's PC from the driver.
