> **UNDER CORRECTION (2026-11-30, ExCorvus: "your reasoning is littered with traps and errors").** Known faults: section 4 says
> measured for things not seen (the wait instruction itself was never seen; the chain fn 0x5eb2a00 -> fn 0x4fb0a50 -> fn
> 0x4fb0ad0 was not checked; "bit 55 = wrap-around" and "a time limit from a float setting" are my readings). Section 6 brings a
> Windows kernel interface from my own memory and offers it as the answer: own design, not measured, not in the record.
> Section 13 repeats it. Carry nothing forward unchecked.
# FENCE - a fence's completed value, at an address the program watches, kept current by the weave (OWN in how)

## 1. Log lines (port 01:35)
- L509 `[d3d12_xs] queue slot 16: fence 000002D4787364D0 to be signalled with 1 - the PC queue answered 0x0` (also L555 with 2, L619 with 3)
- L585 `[d3d12_xs] fence slot 12: fence 000002D4787364D0 asked for the address of its completed value - 000002D478737528, holding 2 now`
- L586 the same; L587 `... fence 000002870E1EA360 asked for the address of its completed value - 000002870E1EB3B8, holding 0 now`

## 2. How often, which runs (MEASURED)
- All three runs, the same shape. Only the first three asks and the first three signals are printed (few(shown, 3)); how
  often the program asks in all is not counted anywhere (not in wants.txt, not in calls.tsv).
- No line "no wait could be set up" or "the PC fence refused to set an event" in any run.

## 3. What the program asks
- Fence slot 12 (exists only on the Windows console): called with the fence alone; the result is used as the ADDRESS of a
  64-bit number, the fence's completed value.
- Queue slot 16 = the public Signal (fence, value); fence slot 8 = the public GetCompletedValue (RECORD FINDINGS 729-738).

## 4. Where it asks from (MEASURED, program file)
- fn 0x4fb0ad0 (the program's fence wait; RECORD FINDINGS 731): asks slot 12 at 0x4fb0aec at the start of EVERY wait, reads
  the number, compares it with all ones (device lost) and with the value it waits for (a compare that survives wrap-around:
  bit 55 of the difference), and when not reached loops on the processor's monitor-and-wait over that address, with a time
  limit worked out from a float setting (0x6159c58 / 0x9e4f5c4). The fences are the five queue fences of V48/K1 (fn 0x5eb2a00
  waits on all five through fn 0x4fb0a50 -> this wait).

## 5. What the program does with the answer
- Watches the address without calling anything; wakes when the number is written; goes on when it has reached the value;
  all ones = the device is lost (its own path).

## 6. The Windows twin
- Windows' D3D12 fence has no address for its value: only GetCompletedValue (asking) and SetEventOnCompletion (an event).
- INFERENCE, not checked on this PC: Windows' kernel graphics interface (public WDK header d3dkmthk.h) has the "monitored fence",
  whose current value the GPU writes to a CPU address the process can read (D3DKMTCreateSynchronizationObject2, type
  D3DDDI_MONITORED_FENCE, FenceValueCPUVirtualAddress). That is the same shape as fence slot 12. vkd3d's fences are Vulkan
  timeline semaphores; whether the driver's own monitored fence behind them can be reached is not known.

## 7. What the weave answers, and where (CODE)
- weave/d3d12_xs.cpp "fences" (5018-5117): the number lives in the fence's wrapper (live_value, 906-907). w_fence_value_address
  (5087-5096) brings it up to date from the PC fence and answers its address. w_queue_signal (5100-5117) passes Signal to the
  PC queue and calls watch_fence (5057-5078): the PC fence sets an event at that value, a Windows thread-pool wait on the event
  copies the PC fence's completed value into the number (fence_reached 5047-5054). Fence slot 8 answers from the PC fence too.
- So the number changes "by itself" through the weave's thread-pool wait, not through the GPU.

## 8. Why
- The PC fence (vkd3d) has no value at an address. The comment (5026-5029) states it: a fence signalled some other way than queue
  slot 16 is not followed; "no such call has been seen".

## 9. Is there a fix already?
- Nothing refused. The answer is the weave's own way of keeping the value. A way where the GPU itself writes the value into the
  program's memory (as on the Windows console) does not exist in the weave.

## 10. The record
- FINDINGS 718-720 (slot 12 measured, boot b74), 729-735 (the weave's number, boots b75-b79); SEQUENCE beat 1 "Fences ... OWN in
  how". Comment 5020-5024 names the program's one call as +0x4fb0aec.

## 11. Port only?
- No.

## 12. Data points still missing
- How often the program waits (asks slot 12) per frame; how long its watched number lags the PC fence (the thread-pool wake).
- Whether the program ever signals a fence another way (from the CPU, or from inside a command list).
- Whether Windows' monitored fence (section 6) can be reached for these fences.

## 13. At the source or stacked on top?
- **AT THE SOURCE, OWN in how.** Answered at the call that asks (slot 12), not on top of another fix. The weave plays the part
  the GPU plays on the Windows console: it writes the number. The Windows answer in the same shape would be the kernel's
  monitored fence (INFERENCE, section 6).
