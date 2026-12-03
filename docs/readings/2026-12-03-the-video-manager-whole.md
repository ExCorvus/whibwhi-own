# The program's video manager, read whole from its set-up to the opener (2026-12-03)

ExCorvus, 2026-12-03, on the open ends of the reading before this one
(`2026-12-03-who-opens-the-video.md`): "find it out, it needs to be perfect. and write it down".

Read only, in the executable of the user's own copy, with `measure/pe_image.py`. Addresses are offsets in the
image. Nothing was built and nothing was started. This is a reading: it says what the code is, not what to do.
Each statement below was read from the instructions themselves; where something is taken from shape and not from
an instruction, it says so.

## A correction first

The reading before this one said "the records are the program's user-interface movies" and "the video is a part of
a user-interface movie". **That was wrong.** It was taken from the nearness of some addresses, not from an
instruction. The records are the video manager's own: one record per video that was asked for. The
user-interface movies have nothing to do with it as far as this reading goes.

## 1. The set-up (fn 0x577f500)

One function sets the whole thing up, once:

- it prepares an array of **58 records of 0x940 bytes** each (image+0x9165b98 to image+0x9187418; the number of
  records in use is the dword directly behind the array, at image+0x9187418);
- it calls fn 0x15e3c10, which hands the video library (Bink2Scarlett.dll) the program's four file functions and
  two memory functions, starts up to four of the library's decoder threads, and starts **one thread of the
  program's own**, the video worker (body fn 0x442fa80, stack 0x10000);
- at image+0x577f9a7 it writes 1 into the byte at image+0x91874b2. That byte is the manager's switch: the walk
  (section 4) does nothing while it is not 1. The only other place that writes it is the shut-down, fn 0x3a1a860.

## 2. The list of videos the program knows

- A table at image+0x9165910 (its size at image+0x9165908) holds one entry per known video: the hash of its name,
  and two texts (read from the shape of fn 0x1a3f700, which looks an entry up by hash and gives both texts back).
- The table is filled by two functions, fn 0x19f23a0 and fn 0x39cccf0. Both carry the texts 'movies/' and '.bk2'.
  Neither is called directly from anywhere: each lies once in a table of function addresses, so they are called
  back by something that was handed that table. By their shape they are called once per file found. Who calls
  them, and when, was not read.
- fn 0x3a1b7d0 answers "is there a video of this name" from that table.

## 3. Asking for a video (fn 0x18501e0, fn 0x3a16260, fn 0x3a167e0)

- fn 0x18501e0 is the one door. It is called from nine places (fn 0x184f100, 0x184fc00, 0x1b39130, 0x2261790,
  0x335ab60, 0x3a15f00, 0x3a16090, 0x3a1b4f0, 0x5bac680). One of them, fn 0x5bac680, builds the name itself: it
  takes a name, takes '.bk2' off its end, hashes it, and asks only if the table of section 2 knows it.
- The asker hands over a small description: the name's hash first (the value 0xb7003dff means "none" and is
  answered with nothing), a kind as a word at +4, and flags.
- fn 0x3a16260 looks the hash up in the table of section 2. **Where the table does not know the name, nothing is
  made and the answer is 0.** Where it does: an existing record of that video is taken again (its count of users
  at record+0x4fc goes up), or a free record is taken (fn 0x3a16770: the first whose pointer at record+8 is empty)
  and a new video object of 0x248 bytes is made for it (fn 0x16136b0) and put into state 1.
- A record, as far as it was read: +8 the video object; +0x4c8 its number; +0x4cc the name's hash; +0x4fc users;
  +0x50d, +0x50e, +0x5c0 flags from the description; +0x520 the kind; +0x570 to +0x598 handles of things asked of
  the streaming; +0x5f4 which part is being loaded (-1: none); +0x694 "set up"; +0x698 a copy of the full
  description (0x2a8 bytes), which begins with the video's name as a text and holds a second text at +0x100.
- fn 0x3a167e0 finishes the record. For a video without the flag at record+0x50d it asks nothing of the streaming
  for parts and puts the object straight through states 4, 5 and 6. With the flag it copies up to four parts from
  the description and, when the asker wants it at once, calls the opener on the asker's own thread (fn 0x442fe20).

## 4. The walk (fn 0x3a1aeb0, fn 0x3a1ac50, fn 0x3a18620)

- fn 0x3a1aeb0 runs only while the switch is 1. It calls fn 0x3a1ac50, which calls fn 0x3a18620 once for every
  record in use. It is reached from fn 0x2611090 (a function of 19,691 bytes, itself reached from the job entry
  fn 0x3d95e20) and from fn 0x2257700.
- fn 0x3a18620 leaves at once for a record that has no video object or is not set up (record+0x694). Otherwise it
  moves the video forward by its state. It is 5,541 bytes; what was read of it in full is its beginning, the part
  that sends the request to open, and the part after state 6. The rest was read by its calls only.

## 5. The video object's states

The state is one byte at object+0x1c4. It is written by exchange in exactly twelve places in the whole program
(every place was listed by a search of the code, not picked):

| state | written by | reached from | what happens there |
|---|---|---|---|
| 0 | fn 0x16136f0 | the making of the object | fresh |
| 1 | piece 0x16136e0 | fn 0x16136b0, 0x3a16260, 0x3a167e0, 0x3a18620 | asked for |
| 2 | piece 0x442ee40 | fn 0x442edc0 | a request of kind 2 was put into the ring |
| 3 | piece 0x442efd0 | fn 0x442ef20 (the worker's kind 2), fn 0x3a18620 | prepared |
| 4 | piece 0x442ef10 | fn 0x442ee50, 0x3a167e0, 0x3a18620 | a request to open (kind 4) was put into the ring |
| 5 | piece 0x442fd00 | the worker after the opener, fn 0x3a167e0, 0x3a18620 | the opener has come back |
| 6 | piece 0x442fe60 | fn 0x3a167e0, 0x3a18620 | ready for its pictures |
| 7 | piece 0x442f0a0 | fn 0x199ef20 | the second opener ('TXT_') has run |
| 8 | piece 0x442f160 | fn 0x442f0b0 | |
| 9 | piece 0x18bea80 | fn 0x5536e00 (it un-pauses the video) | playing |
| 10 | piece 0x442e8a0 | fn 0x1978140, 0x3a18620, 0x3a19c50 | being closed |
| 11 | piece 0x19463d0 | fn 0x1946220 (the file function handed to the video library), 0x199ef20, 0x3a18620, 0x3a19c00, 0x442ef20 | failed or ended |

What the states between 6 and 9 mean is taken from which video-library functions the writers call, not read
further. A search for plain writes of a fixed number to +0x1c4 found ten more places, all in functions that have
nothing else of the video manager in them; they are taken to be other objects.

## 6. The worker and its ring (fn 0x442fa80, fn 0x20eebc0)

- The worker waits on a counter (image+0x9dd6e88) and takes one request at a time out of a ring of 66 requests
  of 0x3e0 bytes (image+0x9dc6e98; how many wait is the dword at image+0x9dd6e80). A request is: its kind as a
  byte, the video object, and a copy of the description.
- The six kinds, read from the worker's own jump table (image+0x6767d1c):

| kind | the worker does | made by |
|---|---|---|
| 0 | the second opener, fn 0x199ef20 (through fn 0x442efe0 to BinkOpenWithOptions) | fn 0x442f260, from fn 0x3a18620 |
| 1 | closes (fn 0x442e8b0, BinkClose) | no direct maker found |
| 2 | prepares (fn 0x442ef20) | fn 0x442edc0, from fn 0x3a18620 |
| 3 | calls a function the set-up was handed (image+0x9dd6ec0) | fn 0x442f170, from fn 0x1850b00 |
| 4 | the opener, fn 0x442ea70 (BinkOpenWithOptions) | fn 0x442ee50, from fn 0x3a18620 |
| 5 | ends the thread | fn 0x442fd10, from the shut-down |

- So the "second way into the ring" the reading before left open (fn 0x442f170) is kind 3: it opens nothing.
- **BinkOpenWithOptions is reached in three ways and no other:** the worker's kind 4, the worker's kind 0, and
  fn 0x442fe20 on the asker's own thread. All three begin in fn 0x3a167e0 or fn 0x3a18620, that is, with a record.

## 7. What a video waits for

- A handle of something asked of the streaming is a dword: bit 0x10000000 says it is in use, and fn 0x4e7ac10
  ("is it loaded") sets bit 0x40000000 in it once the streaming says yes.
- In fn 0x3a18620, before the request to open is sent (image+0x3a18bd0): the handle of the part being loaded
  (record+0x570 + 8 x the number at record+0x5f4) must be loaded; where it is not, the function goes on without
  sending, and the walk comes again. The object must be in state 1 (or 3 where the record has a source of its own,
  record+0x5f2).
- A video without the flag at record+0x50d has no parts and does not wait there at all: fn 0x3a167e0 has already
  put it into state 6.

## What it says, in one chain

A video plays only if every link holds, in this order:

1. the set-up has run (the switch at image+0x91874b2 is 1, the worker thread exists);
2. the table of known videos holds the video's name (filled by the two call-backs of section 2);
3. somebody asks for it through fn 0x18501e0, so a record and a video object exist (state 1);
4. the walk runs and moves the object forward; where the video has streamed parts, each must be loaded;
5. a request reaches the worker, and the worker calls the video library to open.

Every start so far shows link 5 never happening. The executable alone cannot say which of the links 1 to 4 is
the first that does not hold: that is in the program's memory while it runs.

## What only a start can say

All of it lies at fixed places, readable from beside the program without touching it:

- the switch (image+0x91874b2) and the number of records in use (image+0x9187418);
- how many videos the table of section 2 knows (image+0x9165908 and the table behind image+0x9165910);
- for each record in use: its name (the text at record+0x698), its kind, its flags, the object's state byte, the
  part number and the handles with their loaded bit;
- how many requests wait in the ring (image+0x9dd6e80).

## Not read

- Who calls the two call-backs that fill the table of known videos, and from what.
- The nine askers beyond fn 0x5bac680: which part of the program each belongs to.
- The middle of fn 0x3a18620 (the handling of parts 2 to 4 of a video in several parts) and what states 7 and 8
  stand for.
