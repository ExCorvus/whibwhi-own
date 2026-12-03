# Port start 03:04:58, 2026-12-03

ExCorvus started the port by her own hand (whiwhi f1c2fd8 in the port: the video look writes the drawing pipelines answered "no"; nothing copied off the card): "started until the crash but the crash is not of matter. we are working on the video, check the thing we are meant to check".

**How it ended, written first:** at 210.4 s the program itself faulted, a write at address 0 at image+0x23cf683 (unwind +0x2215c35, +0x2215eca), on one of its own threads. No device was lost and the graphics driver did not fail. Not worked on, on her word.

**The thing to check: are drawing pipelines answered "no" while the intro plays?**

- The intro's object is held as playing from 67.4 s on.
- Answers "no" at device slot 86, by the second: 4.3 s (6), 12.4 s (254), 13.4 s (688), 15.4 s (2), 31.4 s (3), 33.4 s (1,231), 65.4 s (4,441), 66.4 s (1,808), then **none at all until 106.4 s** (2), then 116.4 s to 120.4 s (23,481 in five seconds), 177.5 s (1), 179.5 s (1).
- **So for the first 39 seconds of the playing intro not one drawing pipeline is answered "no".** The explanation of the reading before this start (the intro's draw is left out because its pipeline is refused, and the program asks for it again in every frame) is not what happens: nothing is asked again in those seconds.
- A gap of the look's, the agent's: every refusal was written under one request ("request 1"). The print that was to tell requests apart is taken from details that are not there at that place in the code, so all requests got the same print. The times and counts are right; which request each one was is not in the log. The log's own list of reasons (61 different ones in this start) shows they are many different requests.

**What it leaves open:** a pipeline refused once before the intro and not asked for again while it plays cannot be told from a pipeline that was made. The last burst of "no" before the intro is at 65.4 s and 66.4 s, 6,249 answers, one to two seconds before the intro's object goes to playing.

Files: weave-log.txt (the PC account's name replaced by <user>).
