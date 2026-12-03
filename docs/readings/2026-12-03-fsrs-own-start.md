# FSR's own start (reading, 2026-12-03)

ExCorvus: "create the video correctly it is rendered by FSR." (ten times). Rules A, B and C.

Read: the lines of FSR and of the weave's stand-in under the driver library's name, in the logs of today's starts (03:31, 10:49, 11:02, 11:18), in the order they come; and the record of this morning (FINDINGS 2026-12-03 01:18 and "the interface nobody had described"). Nothing inside FSR was opened. Nothing was built.

## FSR's start, call by call

| Order | What happens | The answer it gets |
|---|---|---|
| 1 | the game's "make FSR": AMD's Direct3D FSR loader is loaded | loaded |
| 2 | FSR asks the driver library for its interface | the weave's stand-in gives its own, which hands FSR's question on |
| 3 | FSR's one question, a block of 96 bytes | the driver's own FSR 4 library answers it, success |
| 4 | FSR asks for the factory (014937ec-...) | an object "that hands out the second and does nothing else" |
| 5 | FSR asks the factory, twice, for the card's own interface (f714e11a-...): which matrices can this card multiply | **"no such interface"** |
| 6 | the make comes back | success; asked which FSR it is: **"3.1.6"** |
| 7 | the game's one question to FSR (the jitter count) | answered |
| 8 | the game's first dispatch | not before 268.8 s, in the one start that ran that long |

## What it says

- **The first call of FSR's start that is not answered in full is step 5**, with step 4 before it answered by an object that does nothing. FSR asks the card what it can do and is told the card has no such interface. The interface for the shader abilities (ba019d53-...) is also given as an object whose three methods do nothing.
- **After that FSR makes the older upscaler, 3.1.6.** On AMD's Vulkan FSR the same library had named itself 4.1.2.
- **The same in every start read:** made once, asked once (at 32.9 s, 112.9 s, 34.2 s, 127.2 s), and no dispatch while the intro runs. The only dispatch seen today is at 268.8 s.
- **The card's answer exists on our side:** the graphics library asks the Vulkan driver for exactly these matrix kinds and holds the result (FINDINGS, "the interface nobody had described"). Nothing carries it to where FSR asks.

## Not established

- What FSR expects in the list of matrix kinds, entry by entry, and what it then asks of "check support" and "enable". The public description of these interfaces was read once this morning for what they are, not for their layout.
- That FSR chose 3.1.6 because of step 5. It comes directly before; the driver's library's answer in step 3 is another possible reason.
- Why the game does not dispatch FSR while the intro runs.
