# Port start 03:17:00, 2026-12-03

ExCorvus started the port by her own hand (whiwhi 55ecbd2 in the port: the video look reads the program's screen surfaces from their memory; nothing copied off the card): "it's still black. i think you are not putting the layers correctly. you need to work from inside out".

**How it ended, written first:** the log ends at 103.5 s with no fault line and no lost device; the graphics driver did not fail.

**What she saw:** black.

**What the look wrote about the screen surfaces** (0 and 1: the two of 3840 x 2160, which the program presents as plane 1; 2 and 3: the two of 1920 x 1080, which it presents as plane 0):

- Surfaces 2 and 3 read empty in the whole start: no pixel with a colour, transparency 0 in every pixel.
- Surfaces 0 and 1 read empty up to 62.4 s (the last look written before the change).
- 68.4 s, the look at which the intro's object is first held as playing: both are full of colour, transparency 255 in every pixel, brightest value 249, and the same at every look up to 81.4 s.
- 82.4 s to 86.4 s: surface 0 changes at every look, 14% to 87% of its pixels with a colour and the rest with transparency 0, brightest value 17 to 44; surface 1 full and solid, brightest value 17 from 83.4 s.
- 87.5 s to 98.5 s: both full, solid, brightest value 17, the same at every look.
- 93.5 s: the intro's object goes from playing to "ready for its pictures" (state 6); 99.5 s: playing again, and at that look both surfaces read empty.
- 100.5 s to 103.5 s: both full of colour and solid again, brightest value 196 to 255, changed at every look; surface 0 partly with transparency 0 (83%, 40%, 8%).
- The intro's nine layers change at every look while it is held as playing, largest value 255.
- Answers "no" at device slot 86 while it is held as playing: 2, at 102.5 s.

**What it says:**

- The look sees what the card draws: the surfaces go from empty to filled and change.
- Of the three cases the look was built to tell apart, "a picture drawn with transparency 0" is not what happens: where the large surfaces hold a picture it is solid.
- The log does not say what the pictures are (the still one from 68.4 s, the dark one, the bright changing one from 100.5 s), and not what reached the window.
- How the weave lays the planes at present (its code, built 2026-12-01): plane 1 at the bottom, opaque; plane 0 over it with its own transparency. With plane 0 read as transparency 0 everywhere and plane 1 solid, that laying would show plane 1. She saw black. The two do not fit, and the log does not say where they part.

Files: weave-log.txt (the PC account's name replaced by <user>).
