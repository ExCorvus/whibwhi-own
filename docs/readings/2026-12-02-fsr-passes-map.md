# FSR's 29 passes: what each one declares and what it asks for (heard 2026-12-02)

Heard by the weave in the port start of 18:00 on 2026-12-02 (runs/2026-12-02-1800-port), by listening only: what
each pass says about itself in its own description part, the names FSR gives its own pictures and buffers, and what
FSR sets on its list before a pass shines. The passes' code was not opened and AMD's library was not read.
ExCorvus: "fsr's shaders are raytracing and when you read how they work you need to be careful. they are the key to
all of this probably. these are probably hidden textures or something".

## FSR's own things (made about 24 s after the start, before the account prompt)

| name | what | views FSR makes |
| --- | --- | --- |
| FSR4UPSCALER_Recurrent | picture 1920 x 1080, format 28 | read, write |
| FSR4UPSCALER_History | picture 1920 x 1080, format 10 | read, write |
| FSR4UPSCALER_HistoryReprojected | picture 1920 x 1080, format 10 | read, write |
| FSR4UPSCALER_RcasIntermediary | picture 1920 x 1080, format 67 | read, write |
| FSR4UPSCALER_Luma_Mip_5 | picture 80 x 45, format 41 | read, write |
| FSR4UPSCALER_DefaultExposure | picture 1 x 1, format 16 | read only |
| FSR4UPSCALER_SpdAtomicCounter | picture 1 x 1, format 42 | read, write |
| FSR4UPSCALER_AutoExposure | buffer of 8 bytes | read, write |
| FSR4UPSCALER_ScratchBuffer | buffer of 21,045,760 bytes | read, write |
| FSR4UPSCALER_InitializerBuffer | buffer of 131,072 bytes | **read only** |

At its first dispatch FSR also makes views of four pictures that are not its own and carry no name (the program
hands them over): 1280 x 720 format 10 (read, write), 1280 x 720 format 19 seen as 21 (read), 1280 x 720 format 34
(read, write), 1920 x 1080 format 67 (read, write). FSR was made for a largest render size of 1280 x 720.

## The passes

"Picture" and "buffer" are the kinds the pass itself declares (a picture to read is its kind 3, a raw buffer to
read 4, a picture to write 6, a raw buffer to write 7); the number behind is the register. "Shines" says whether
the pass asked to run in FSR's first dispatch; every one that asked was held by the weave, none has run on the card.

| pass | bytes | thread group | lanes | constants (register) | reads | writes | shines |
| --- | --- | --- | --- | --- | --- | --- | --- |
| SPD_AUTOEXPOSURE | 6416 | 256 | any | 0 | picture 0 | pictures 0, 1; buffer 2 | 1st |
| PASS_0 | 5980 | 256 | any | 1 (and one sampler, 0) | pictures 0, 1, 2, 3, 4; buffers 17, 18 | picture 3; buffer 11 | 2nd |
| PASS_1 | 1764 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_2 | 9976 | 64 | any | 0 | buffer 18 | buffer 11 | 3rd |
| PASS_3 | 1764 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_4 | 11512 | 128 | 32 | 0 | buffer 18 | buffer 11 | 4th |
| PASS_5 | 1764 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_6 | 5176 | 32 | any | 0 | buffer 18 | buffer 11 | no |
| PASS_7 | 1764 | 32 | any | 0 | nothing | buffer 11 | 5th |
| PASS_8 | 17912 | 32 | any | 0 | buffer 18 | buffer 11 | 6th |
| PASS_9 | 1764 | 32 | any | 0 | nothing | buffer 11 | 7th |
| PASS_10 | 22968 | 128 | 32 | 0 | buffer 18 | buffer 11 | 8th |
| PASS_11 | 1764 | 32 | any | 0 | nothing | buffer 11 | 9th |
| PASS_12 | 15032 | 64 | any | 0 | buffer 18 | buffer 11 | no |
| PASS_13 | 1828 | 32 | any | 0 | nothing | buffer 11 | 10th |
| PASS_14 | 27320 | 64 | 64 | 0 | buffer 18 | buffer 11 | 11th |
| PASS_15 | 1828 | 32 | any | 0 | nothing | buffer 11 | 12th |
| PASS_16 | 26872 | 64 | 64 | 0 | buffer 18 | buffer 11 | 13th |
| PASS_17 | 1828 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_18 | 42616 | 64 | 64 | 0 | buffer 18 | buffer 11 | 14th |
| PASS_19 | 1764 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_20 | 18040 | 32 | any | 0 | buffer 18 | buffer 11 | 15th |
| PASS_21 | 1768 | 32 | any | 0 | nothing | buffer 11 | 16th |
| PASS_22 | 18360 | 32 | any | 0 | buffer 18 | buffer 11 | 17th |
| PASS_23 | 1768 | 32 | any | 0 | nothing | buffer 11 | no |
| PASS_24 | 9856 | 64 | any | none | buffer 18 | buffer 11 | 18th |
| PASS_25 | 1768 | 32 | any | 0 | nothing | buffer 11 | 19th |
| PASS_26 | 24108 | 256 | any | 0 and 1 | pictures 3, 9; buffer 17 | pictures 1, 2, 6; buffer 11 | 20th |
| RCAS | 4376 | 64 | any | 0 | buffer 17; picture 18 | picture 11 | no |

Every thread group is n x 1 x 1. "Lanes 32" or "64" is the pass's own word that it needs that many lanes side by
side on the card; "any" is 0 to the largest number.

## What it shows

- **The chain works inside one buffer.** Every pass from PASS_0 to PASS_26 writes the raw buffer at register 11.
  Only the first and the last touch pictures: PASS_0 reads five pictures and PASS_26 writes three. Everything
  between them reads nothing but one raw buffer (register 18) and writes one (register 11). FSR has exactly two
  large buffers of its own: the ScratchBuffer of 21 MB, with views to read and to write, and the InitializerBuffer
  of 131,072 bytes, with a view to read only.
- **By kind, not heard:** the buffer every pass writes at 11 can only be the ScratchBuffer, and the buffer the
  working passes read at 18 is the ScratchBuffer or the InitializerBuffer. Which of the two lies at 18 and at 17
  was not heard (see below).
- **The read-only buffer is the one nobody fills in the log.** FSR makes the InitializerBuffer, makes one view to
  read it, and the log has no line of anything being put into it. The listening does not cover copies yet, so this
  is "not heard", not "not done". If something is hidden in FSR's own things, this is the candidate: 131,072 bytes
  that every pass may read and none may write.
- **Small passes between the large ones.** Thirteen passes of 1,764 to 1,828 bytes declare no input at all: one
  block of constants and the buffer at 11 to write. They sit between the large passes (1, 3, 5 ... 25).
- **Not every pass shines.** In the first dispatch 20 of the 29 ask to run, in the order of the table. PASS_1, 3,
  5, 6, 12, 17, 19, 23 and RCAS do not.
- **How FSR sets a pass on its list:** root parameter 0 is a table with room for 13 views to write and root
  parameter 1 a table with room for 21 views to read (from the distance between the tables; for SPD_AUTOEXPOSURE 3
  and 1, as many as it declares); root parameter 2 is the pass's own constants, 0x200 bytes further for each pass;
  root parameter 3 is one block of constants shared by all (PASS_26 has its own).

## What the listening did not hear

- **Which view lies at which register.** FSR makes its views in one part of the heap and the tables a pass shines
  with lie in another part: FSR copies its views there, and the weave did not listen at the copy. So for every table
  the log says "none heard at its first place".
- **The passes' own root signatures.** Each pass carries one (260 bytes in PASS_0); the weave's reader for the PC's
  form does not read it.
- **Copies into FSR's buffers** (who fills the InitializerBuffer, and with what size).
