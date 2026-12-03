# What AMD's Direct3D FSR asks of the driver library, read in the stand-in others built (2026-12-03; a reading, nothing built)

ExCorvus: "do step 1" (of the layout "the correct FSR is the Direct3D one": read the one question).

**What was read.** The public source of the stand-in for AMD's driver library that Valve's Wine for Proton carries: `dlls/amdxc64/main.c`, `amdxc_interfaces.idl` and `amdxc64.spec` in the repository ValveSoftware/wine, branch `bleeding-edge`, as of 2026-12-03. Written by Etaash Mathamsetty (copyright 2023 and 2025), under the GNU Lesser General Public License 2.1 or later. Read for what it shows about the interface; nothing of it is copied into this repository. Beside it: the names of the entries of three libraries on this PC (names only, nothing opened), and the comment in our own fork (`libs/vkd3d/device.c`, from upstream vkd3d-proton).

## What FSR asks

1. AMD's own libraries (FSR, Anti-Lag) check whether a library named `amdxc64.dll` is in the process, and call into it. On Windows that name is AMD's Direct3D 12 driver.
2. They call its entry `AmdExtD3DCreateInterface(the device, which interface, where to put it)`.
3. For FSR the interface asked for is one AMD calls `IAmdExtFfxApi` (its number: b58d6601-7401-4234-8180-6febfc0e484c). It has one method of its own: `UpdateFfxApiProvider(a block of data, its size)`.
4. That method is the whole question: "here is the provider I would use; give me the one to use". The driver answers by handing the block to its own FSR 4 library, `amdxcffx64.dll`, through that library's entry of the same name, and returning what it returns.

## What the stand-in does

- It offers the driver library's two entries, `AmdExtD3DCreateInterface` and `AmdGetDxcModuleHandle`. (The second returns the program's own module.)
- Asked for the FSR interface, it gives an object of its own. Its one method loads `amdxcffx64.dll`, finds `UpdateFfxApiProvider` in it and passes the call on. It does so when the card is one it knows, or when a setting says so; otherwise it answers "no such interface", and FSR goes on with the provider it has.
- Asked for the Anti-Lag interface (44085fbe-e839-40c5-bf38-0ebc5ab4d0a6), it asks the graphics device itself, which answers. Our fork has that answer.
- It is asked for two more interfaces it only knows by number and gives empty answers to (014937ec-9288-446f-a9ac-d75a8e3a984f, and through it ba019d53-ccab-4cbd-b56a-7230ed4330ad, with three methods that do nothing).
- Anything else: "no such interface".

So FSR asks the driver library for more than one thing, but the stand-in answers only the FSR one with real work, and that has been enough for others.

## What is on this PC (names of entries only)

| Library | Where | Its named entries |
|---|---|---|
| `amdxc64.dll` | Windows' system folder, 140 KB | `AmdExtD3DCreateInterface`, `AmdGetDxcModuleHandle` |
| `amdxcffx64.dll` | the driver's own folder, 85 MB | `UpdateFfxApiProvider`, `UpdateFfxApiProviderEx` |
| `amd_fidelityfx_upscaler_dx12.dll` | set aside beside the port, 57 MB | the five public calls of AMD's interface |

The driver library's two entries are exactly the two the stand-in offers. The driver's FSR 4 library has the entry the stand-in calls, and a second one with "Ex" in its name that the stand-in read here does not use.

## What our fork says about it (upstream's own comment)

"various AMD provided dlls like FSR and AntiLag check if amdxc64.dll is loaded, then attempt calling into it. On Proton, this DLL is purely a shim intended to forward calls to where they belong." And: "Don't try to load the native amdxc64.dll, that will only crash since AMD's driver will assume certain things about their own ID3D12Device implementation." The fork loads a library of that name only when it runs under Wine; on plain Windows it loads none.

That second sentence is the stop in our own record: FINDINGS 2026-12-01, "the driver's FSR and the port's device do not meet".

## Not known from this reading

- Which of the two libraries FSR 4 itself comes from when both are there: the upscaler library beside the program (4.1.2) or the driver's `amdxcffx64.dll`. Accounts by others say the newer one is used.
- Whether the real `amdxc64.dll` is in the port's process before a stand-in could take its name, and who loads it.
- What the "Ex" entry is for.
