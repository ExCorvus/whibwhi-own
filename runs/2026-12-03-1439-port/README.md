# Port start 14:39:44, 2026-12-03 (started and watched by the agent)

Started by the agent at ExCorvus's standing word ("you can start the game when we test it too"), A pressed by her at the prompt; the agent watched the window with screenshots (nothing saved). Whiwhi 774afbf, unchanged since 14:32.

**How it ended, written first:** a fault at 172.351 s on thread 36168, a write at 0xffffffff00000021 inside AMD's Vulkan driver library (amdvlk64.dll by the stack words), then the graphics library's "Failed to submit queue(s), vr -4" (the device lost). ExCorvus: it crashed "because the world wasn't able to load completely yet". Not read further (rule B).

**What was on the screen, next to the log (seconds of the start):**

| seconds | the screen | the log |
|---|---|---|
| about 25 and 50 | black | mode 1, mode 2 from 35.4 s; FSR made at 35.1 s |
| about 75 | an even dark grey, no prompt, no picture | 72.4 s the intro video playing; the number at 0x98f828c 1, 3, 13 |
| from about 83 | the loading pictures (two character artworks, changing) | 82.4 s the named screens' machine holds the name 0x5b5eeffe |
| about 150 | the loading pictures | mode 2 |

- ExCorvus: "do you see the gap? the a button prompt nothing and then the loading." Where the A prompt and the intro should be, the screen is an even dark grey (the video look's "brightest value 17" of the earlier starts), then the loading pictures come.
- Mode 0 at 168.6 s, the colour event's end has asked (as at 14:32, at 160.5 s); mode 5 not seen before the fault.

Files: weave-log.txt (the PC account's name replaced by <user>).
