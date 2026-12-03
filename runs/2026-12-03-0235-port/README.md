# Port start 02:35:24, 2026-12-03

ExCorvus started the port by her own hand (whiwhi 688897c in the port: the video look also reads the bytes in the video's layers and counts the views asked of them): "it takes pretty long to load, so these times are not exactly correct, but that is ok. i am done with the run". The log ends at about 90 s; no fault, no lost device.

**What the look shows** ("[video look]" in weave-log.txt)

- As at 02:22: the set-up by 13.3 s; the intro (`RSG_STINGER.bk2`) asked for and prepared by 34.3 s; it waits for one streamed thing until about 70 s; then its object is held as playing.
- **Place 1 holds.** At 70.4 s the nine layers are there and every byte looked at is zero. From 73.4 s on every byte looked at in every layer is not zero, and each layer's content is different at every look, once a second, until the log ends (18 looks, 171 lines). The three large layers hold values across nearly the whole range (for example 1 to 255); the six small ones lie around the middle (for example 81 to 204), as brightness and colour layers of a picture do.
- So the video library's threads write real frames into the pool pages the program got from Map, one after another, while the sound plays.
- **Place 3 is not answered.** In all 171 lines the count of views asked at a layer's address is 0. But that counter stands only at device slot 70, the view asked by address. The program can also ask a view of a texture by the texture itself (device slot 18), which the weave passes on without writing anything down. So "no view was asked" cannot be said: only "none by address".

**What it does not show:** places 2 and 4 (whether the card's texture on those pages shows the bytes, and whether the draw lands in the presented picture).

Files: weave-log.txt (the PC account's name replaced by <user>).
