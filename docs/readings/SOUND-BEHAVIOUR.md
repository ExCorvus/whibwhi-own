# What the program's sound behaves like (reading, 2026-11-30, read only, no run, nothing changed)

> Written in the agent's working folder on 2026-11-30 and committed as it was written (ExCorvus, 2026-11-30: "you
> can commit every file we create, just not the illegal ones"). A reading, not checked by a second reader. The raw
> listings it names stay on the PC: listings of the program's code are not committed (AGENTS.md, safety rule 2).
> Line numbers of FINDINGS.md in it are those of that afternoon; the Current state block at its top has grown since.
> It finds three places of FINDINGS.md wrong ("mixing and output are the device's", the flag read as a direction)
> and one of [HEART.md](HEART.md); FINDINGS.md is not corrected yet.

ExCorvus: "read into it what the sound behaves like." Her idea, held as a question: "the frames get tangled into opus and
dressed up as sound". Raw readings and scripts: WORK\sound\behaviour\ (rd.py, disp.py, ptrscan.py, engine_readers.py,
clock_readers.py, reach_check.py; a1-a22.txt, d1-d4.txt, p1-p4.txt, *_readers.txt, reach_check.txt, ringcalls8.txt).
Marks: MEASURED (program file or a log), CODE, RECORD (our notes), INFERENCE (my reading).

## FOR EXCORVUS, in plain words
- The sound has a pulse. The heart makes one small slice of sound per beat, always the same size (a few thousandths of
  a second). It only beats when the program's own outgoing sound buffers have room, and Windows' own spatial sound
  empties those buffers as it plays. So Windows playing sets the pace: Windows takes, the heart refills.
- The pulse is also a clock. The program counts its beats; a separate step the program itself names "audio frame
  timer" turns the count into milliseconds and a time step, and many other parts of the program read that sound clock.
  Every packet sent to be opened carries the beat count of its moment (your start of 16:50 shows it).
- The packets are sound. They lie in the program's sound memory, where the reads from the sound archive land; each has
  a small length mark (the two skipped bytes) and a packet that reads like one Opus slice. After opening, the program
  turns them into plain samples, mixes everything itself and writes it into a buffer Windows' spatial sound hands it.
  The sound chip and the stream channel only open (decode). Mixing and output are the program's and Windows'.
- Where your idea meets the program: the video. The program gives the video player its own sound connection. The
  video's sound does not go through Opus: it flows into a ring of the program's, and each beat the heart takes one slice
  of it and puts it on front left and right. The video player decides "wait, or show the next picture", with the
  program's sound as its sound, so the video's pictures may well be timed by the heart. That last step happens inside
  the video player and is not read.
- Where it does not meet it: no picture or frame data was found going into the Opus road, and the game's own frame
  pacer reaches nothing of the sound.
- Why silent: until 16:50 nothing ever played (no stream, no voice), so the program sent Windows silence; at 16:50 the
  first stream opened and the heart fell at its first packet. What the packets sound like: nobody has heard one opened.

## 1. Where the packets come from
- The two skipped bytes are a 16-bit length (MEASURED): fn 0x4e64480 walks `[len16][len bytes]` packets (movsx word,
  next = +len+2, a 0 length ends a block); blocks are 0x800 bytes (fn 0x4e64af0: next block = base + 0x800). At 16:50
  the queued packet's words were {packet 0x109874170, 0xa2 bytes, stream 0, 48000, 0x5ba} (run.err L1295): 0xa2 = 160
  + 2, so the mark said 160 (INFERENCE from the walker). Payload limit: fn 0x4e64710 takes one packet of at most 0x280
  bytes (cmp 0x281 on len-2) = the 640-byte input slot (MEASURED).
- The packet descriptor (fn 0x4e64710, MEASURED): +0 packet pointer, +8 bytes with mark, +0x10 fill of the stream's
  own ring, +0x14 stream id, +0x18 sample rate field [stream+0xdc], +0x1c the beat count [engine+0x1548] (0x4e64763).
  So 0x5ba = 1,466 beats had passed when stream 0 sent its first packet (MEASURED in the log, layout matches 4 of 4).
- Who fills that memory: the packet lies inside the heap ApuCreateHeap gave (0xFF000000, 0x1C700000 bytes, L699).
  The storage system's reads of audio.rpf land in that heap (L790-836: 0x100d39800 ... 0x1095db6b0; L793 names
  audio.rpf) (MEASURED). Only the first reads of each batch are logged, so the read holding 0x109874170 is not seen:
  that this packet came from audio.rpf is INFERENCE. Only one ApuAlloc is logged, so the program carves the heap itself
  (INFERENCE). No encoder was searched for; FINDINGS 1662 (no codec name in the program) stands.

## 2. When a stream opens, and who asks
- The open (XApu opcode 1) is sent only by fn 0x4ee9920 (MEASURED; the other three senders: fn 0x4f20ad0 submit,
  fn 0x48390 opcode 5, fn 0x4f20900). It belongs to the voice factory fn 0x4ee95f0: kind 0xb makes a stream object of
  0x5b60 bytes (class table 0x65f4730) and opens it; kind 5 and kinds 0-3 make other voices with rings of 0x1f00 /
  0x400 bytes and no open (MEASURED). The log's "+0x18 = 1" is the factory's second argument (MEASURED: 0x4ee965d).
- The factory is reached from fn 0x78560 (three sites in fn 0x4ee8a10) and fn 0x7fc70 (no direct caller). Which game
  part asked for stream 0 at 16:50 (music, front end, ambience): not read. It is not the video (section 5).

## 3. Time: packets, the room, the pace
- Per stream (fn 0x4e641f0, MEASURED): if the packet in flight has its result (state 5), its floats are read into the
  stream's ring at +0x100 as 16-bit (fn 0x4e64b10); then the next packet is sent only when that ring has room for its
  opened samples. One packet in flight per stream (RECORD CHECK-SOUND-AREA-2 4). Each packet = 960 samples, 20 ms at
  48 kHz (RECORD; INFERENCE): about one packet per 3.75 beats as the ring drains (INFERENCE).
- One beat = 0x400 bytes per channel = 256 float samples = 5.333 ms at 48 kHz (MEASURED numbers: the room 0x400 in
  fn 0x5594650; the mix-out writes 0x400 per channel, fn 0x5267720; the clock adds 5333 us per beat at 0x1e9528f;
  0x55555555 >> 28 = x 5.333 in fn 0x25a57b0). 187.5 beats per second when the output drains in real time (INFERENCE).
- The room (fn 0x5594650, MEASURED): for every outgoing ring (one per Windows stream, at output object +0x530, stride
  0x58), ring size minus channel 0's fill must be >= 0x400. Filled by the beat's last step: [vtable+0x80] at 0x6d9153 =
  fn 0x5267350 (vtable 0x65f48b0, stored by the constructor fn 0x5810830) -> fn 0x5267720 writes 256 samples per
  channel (clamped to -1..1) or silence (0x9aea540). Emptied by the output side: fn 0x43adf30 / fn 0x43ae310 copy the
  frames Windows asks for into Windows' buffer; fn 0x43ae0f0 drops 0x780 bytes when more than 0x780 wait (MEASURED).
- The sound thread fn 0x1e95040 picks its way by switches (MEASURED; who sets them):
  A. +0x3cea8 set (the separate output thread fn 0x43adc40 runs): room -> beat, then Sleep(4.333 ms - beat time, 0..5);
     no room -> Sleep 1. That thread is started by fn 0x43adbc0 when byte 0x9aea2b8 == 1; the start-up initialiser
     fn 0x1d0b7a0 writes 1 there beside a setting object (0x9aea288, name hash 0x1ed2e457): default on (MEASURED),
     settable from outside (INFERENCE).
  B. +0x3cebb/+0x3cebc/+0x3ceba: Windows' device lost -> semaphore [+0x3cec8] wakes fn 0x1da8740, which builds the
     device again every 100 ms; meanwhile beats run back to back.
  C. +0x3dd84 (set at 0x5c59595 when Windows' spatial stream was made) without the output thread: room -> beat, then
     wait on Windows' stream events within the 5.333 ms budget and copy (fn 0x43ae310).
  D. +0x3cdf9 (set by fn 0x5a65430 when no device answered, 0x9aea330 = 1): a beat every 5333 us on the clock.
  E. +0x3cdfa: beat + two semaphores (0x9aea320/328); no writer of +0x3cdfa found by displacement scan. Else: a slow
     two-second keep-alive. Which way the port takes: not measured (it needs a log line per way).
- The output thread fn 0x43adc40 (way A): waits up to 100 ms on each Windows stream event (WaitForSingleObject), then
  copies, then Sleep(0): Windows' events drive it (MEASURED). So the chain is: Windows consumes -> event -> copy frees
  room -> the sound thread sees room -> beat (INFERENCE from the measured pieces).
- The beat as a job (fn 0x43ae230, MEASURED): offered to the job system, the sound thread sleeps [0x9ae9988] ms (2, set
  in fn 0x43a6420), then runs the beat itself if no worker took it, else waits for the worker (HEART 2 said "waits").

## 4. Where the opened sound goes (the record contradiction settled)
- Opus streams: floats -> x32767 -> 16-bit -> the stream's own ring (fn 0x4e64b10 -> fn 0x4e64f00) (RECORD, checked).
- fn 0x4e64f00 is a ring WRITE into its first argument (uses the write position +4; fn 0x5267620 is the read, position
  +0), whatever its last flag (MEASURED: fn 0x4e64b10 writes with 0, fn 0x5267720 writes with 1).
- Sound chip voices: fn 0x78120 writes from the chip's 0x1700 voice ring into the program's own ring (RECORD FINDINGS
  2032-2033, consistent with the above). The chip only opens.
- Mix-out and output (MEASURED): fn 0x5267720 takes each output bus's channel buffers (bus +0x670) per Windows stream
  and speaker channel (mask table 0x65f4510 by speaker mode 0x9ab3c74) into the outgoing rings; fn 0x43adf30 per
  Windows stream: BeginUpdatingAudioObjects (+0x40), ActivateSpatialAudioObject per channel once (+0x50),
  ISpatialAudioObject::GetBuffer (+0x18), copy frames x 4 bytes (fn 0x5267620), EndUpdatingAudioObjects (+0x48).
  Set-up (fn 0x43aea20 -> fn 0x5c59500 -> fn 0x1e7f580): CoCreateInstance (device enumerator), a notification client
  registered with Windows (+0x30, client at +0x3ce20: Windows calls back on device changes - INFERENCE from the
  method's place), the active output endpoints listed and their form factor read (headphones/headset -> +0x3dd85),
  the default endpoint, IMMDevice::Activate -> GetMixFormat (channels), Activate ISpatialAudioClient, GetStaticObjectPosition
  per channel (fn 0x5f0bd40), ActivateSpatialAudioStream with one CreateEventA event per stream, category 6; Start
  (+0x28) in fn 0x597fd20, Stop (+0x30) in fn 0x58dc000. Three silent periods are written first (0x1e7fa9f).
- So FINDINGS 1716-1718 ("mixing and output are the device's") is wrong, 1983-1985 right. Also wrong: 1711-1712 (the
  flag as direction) and HEART 1 step 3 (fn 0x43a6b40 reads no clock: its "QPC" came from fn 0x4daa230 sharing the
  range; fn 0x4daa220 is only a jump to ReleaseSemaphore, count 1). Not traced: which call moves a stream's ring
  (+0x100) into a bus buffer (+0x670) - the mixer between them.

## 5. Links between the sound and the frames
- Game picture frames: the frame pacer fn 0x1e0fb30 reaches 25 functions by direct calls (6 levels); none names the
  sound engine pointer 0xa924088; none of the 10 users of the timing table 0x75de4b0 names it either (MEASURED,
  direct calls only; calls through objects not followed). WaitFrameEventX / ScheduleFrameEventX: not read.
- The sound clock (MEASURED): the "audioFrameTimer" step fn 0x25a57b0 (thread fn 0x25a56f0, made in fn 0x5cb1740)
  copies the beat count to 0xaa31c3c, beat count x 5.333 = ms to 0xaa31c34, the ms difference x 0.001 = seconds to
  0xaa31c38, runs updates, then sleeps the rest of 15 ms (INFERENCE: 15 minus the step's own time); its wait/release
  pair 0xaa414f8/0xaa41500 is used only when 0xaa414f4 == 1, and only a zero is written there (code with entries).
  Readers of the ms clock: 14 functions across the program (one names "PtfxFire"/"MapFire"); of the seconds: 3 (fn
  0x1d85720 also writes it); 29 functions read the beat count right after loading 0xa924088 (clock_readers.txt,
  engine_readers.txt). What they drive: not read. +0x1550 (summed number): no reader found by that same pattern.
- The video (MEASURED): fn 0x15e3c10 sets Bink up (the program's own file and memory callbacks, async threads), then
  fn 0x442fce0: byte 0x9dd6ee8 = 0, BinkSetSoundSystem(fn 0x5f172c0, 0); fn 0x5f172c0 hands back fn 0x1a9b300, the
  program's own sound-track open: callbacks room-ready (0x20eeb40), lock (0x442e820), unlock -> ring write (0xb98f70 ->
  0xb99000 -> fn 0x4e64f00), pause/on-off, close; tracks listed in 0x9dc6320 (8 places). fn 0x9efd90 (from fn 0x5446590)
  reads a track's ring, scales it and, with 0x9dd6ee8 == 0, writes 16-bit stereo into the 0x4000-byte ring 0x9ae9948
  (made in fn 0x43a6420). Each beat fn 0x5267720 takes 0x400 bytes from it when there are that many (fn 0x43af0f0) and
  uses them alone for channels 0 and 1. None of the Bink callbacks reaches XApuEnqueueCommand (its 4 callers, above).
- Picture timing of the video (fn 0x2ef0e0, MEASURED): normally BinkWait decides (fn 0x442f9e0); when it says go,
  BinkShouldSkip loops catch up (NextFrame + DoFrameAsync), and a new picture is made on every +0x1f4-th call (+0x1c0
  counts the calls). In the movie's +0x1ec mode the program sets a target picture number +0x1f0 instead of BinkWait
  (its writer not read). Whether BinkWait follows the sound track's drain: inside Bink2Scarlett.dll, not read
  (INFERENCE: likely, since the program supplied the sound track).
- The beat's semaphore (fn 0x43a6b40, MEASURED): for each registered bus in the table 0x9ae9950 (registered by fn
  0x1d1b800, 3 callers), each of its two halves is worked once the beat count >= its stamp + 3, then its semaphore gets
  ReleaseSemaphore(1): a three-beat hand-back to whoever filled that half. Who waits on it: not read.

## 6. Other things the sound's road touches
- Windows itself (COM, the device enumerator, spatial audio, events, semaphores, Sleep, the processor clock) and the
  job system (beats on workers). A second video road exists: Windows' Media Foundation (MFStartup, a source reader
  for "vids" NV12 and "auds", fn 0x33a45c0) writes its sound into the program's rings too (MEASURED: 0x33a5578,
  0x33a5693). chad.dll (XDsp) is part of the circle (RECORD 2286-2300), not read today.

## What stays unknown, and what would settle it
1. What a packet sounds like, and whether "heartbeat" fits the sound itself -> open the logged packets with libopus
   outside the run and let her listen (her decision; rule 2: nothing kept).
2. Which game part opened stream 0 -> read up from fn 0x78560 / fn 0x4ee8a10 to the part that picks the sound.
3. Which way the sound thread takes in the port -> one log line when Windows' spatial stream is made, and per way.
4. Whether BinkWait times the video by the program's sound -> read Bink2Scarlett.dll's BinkWait (the installation's
   own file, read only) or watch the ring 0x9ae9948 against the video's pictures in a run.
5. What the 14 + 4 + 34 readers of the sound clock drive -> read each up to its owner (texts, callers).
6. Who waits on the beat's three-beat semaphore -> read fn 0x5e13840 and the fillers of the halves (+0x28 / +0x2c).
7. The mixer step between a stream's ring and a bus buffer -> follow the callers of fn 0x5267620 (fn 0x5267460).
8. Whether +0x3cdfa (way E) is ever set -> scan the constructor fn 0x5810830 and wide stores over that range.
