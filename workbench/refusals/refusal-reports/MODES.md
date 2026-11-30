# MODES - the screen's list of modes: the weave's three display objects, and format 28 asked instead of 0

Beat 1, the program's display step (done three times in a run). ORDER.md entry 13.

## 1. The log lines (verbatim)
Port of 01:35, lines 114-116 and 119-120:
- `[d3d12_xs] device: asked for IDXGIDevice - the weave's object for the display, answered from Windows' adapter and output`
- `[d3d12_xs] IDXGIDevice (the weave's, for the display): GetAdapter - Windows' adapter of LUID 00000000:00016d30, 0x00000000`
- `[d3d12_xs] IDXGIAdapter (the weave's, for the display): EnumOutputs(0) - Windows answered 0x00000000, \\.\DISPLAY1`
- `[d3d12_xs] IDXGIOutput (the weave's, for the display): GetDisplayModeListX(format 0 -> asked Windows in format 28, flags 0x0, the count) - 47 modes, 0 written, 0x00000000; refresh rates: 60/1`
- the same with `the list) - 47 modes, 47 written, 0x00000000; refresh rates: 60/1`

## 2. How often, which runs (MEASURED)
Each mode line three times in every run (port, boot1, boot2), always 47 modes and only 60/1. (On 2026-11-27 the same
question gave 369 modes with 30 to 180 Hz, FINDINGS 2326-2329: the screen on that output has changed since.)

## 3. What the program asks (MEASURED, program file)
fn 0x2481ca0 clears its byte 0x760e660, asks the device for IDXGIDevice (the public identifier
54ec77fa-1377-44e6-8c32-88fd5f44c84c), then GetAdapter (+0x38), EnumOutputs(0) (+0x38), and the output's method
+0xa8 twice with format 0 and flags 0 (count first, then the list of 32-byte entries).

## 4. Where it asks from (MEASURED; RECORD for the caller)
fn 0x2481ca0, calls at 0x2481d97 and 0x2481dd0; its only caller is fn 0x247ab10, the frame-interval setter
(FINDINGS 2309).

## 5. What the program does with the answer (MEASURED)
It looks at the refresh numerator (+8) of each entry and compares it with 120. If one is 120, the byte 0x760e660
becomes 1; then it stores the refresh (record: 120/1, else 60/1) at 0xa9438d4. fn 0x247ab10 takes the frame interval
from a table by that byte (RECORD, FINDINGS 2312-2313, 2330-2333: 33,333 microseconds is in both rows, so the
program's target is 30 frames a second either way). With 60/1 only, the byte stays 0.

## 6. The Windows twin
On the PC the same answers come from Windows by another road: CreateDXGIFactory1 -> EnumAdapterByLuid ->
EnumOutputs -> IDXGIOutput::GetDisplayModeList(format, flags, count, list). A PC Direct3D 12 device does not give
IDXGIDevice. GetDisplayModeList with format 0 (unknown) lists no modes (measured on her PC on 2026-11-27 with a small
test program).

## 7. What the weave answers, and where (CODE)
weave/d3d12_xs.cpp 1099-1300 (namespace `dxgi_way_back`) and `w_qi` 1306-1320: the device gives the weave's
IDXGIDevice; its three objects have the program's method order; GetAdapter = Windows' adapter of the device's LUID,
EnumOutputs = Windows' own answer, the mode list = Windows' list in 32-byte entries (DXGI_MODE_DESC, then a flags
word 0). Format 0 is asked of Windows as format 28 (R8G8B8A8_UNORM, `kFormatForZero`). Every other method of the
three answers "not implemented" (none was called).

## 8. Why
Comment 1107-1110: for format 0 Windows lists no modes; 28 is the format of the picture the program presents
(measured: its display surfaces are format 28). The entry's flags word 0: the Windows console's mode flags (such as
variable refresh) are not given.

## 9. Is there a fix already, and why is it not used
Not needed for the objects: every value in them is Windows' own. The choice of format 28 is the weave's.

## 10. The record
FINDINGS.md 2307-2316, 2317-2333; SEQUENCE.md 132-140 (marked OWN).

## 11. Port only?
No.

## 12. Data points still missing
- What the Windows console lists for format 0 (all formats? the screen's own?). No public source.
- Whether asking in format 87 (B8G8R8A8, the PC's usual screen format) would list other refresh rates on her screen
  (it usually lists the same; not measured).
- The namespace name `dxgi_way_back` describes a road back from the device to the display, not a later correction;
  noted only because of the rule "no way back".

## 13. At the source or stacked?
**AT THE SOURCE.** The program asks the device for a Windows interface the PC's device lacks; the weave answers there
with Windows' own adapter, screen and list, in the shape the program reads. The one own part, format 28 for 0, is a
stated choice at the same place, and nothing downstream depends on it but the refresh number.
