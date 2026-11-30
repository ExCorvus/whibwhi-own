# The program's player table: layout as the exe uses it (read-only reading, 2026-11-29)

Marks: **M** = MEASURED (place in the exe where it is read), **I** = INFERRED (from what). Offsets are from the
table's start; RVAs are image offsets (address in the process = the image's base + RVA).
Correction to START-ANSWERS.md: the eight slots are not "callback side / frame side". They are a **live** group
(edited under the table's lock by the callbacks AND by the frame's binder) and a **copy** group (filled from the live
group once per update pass). And the "no owner" list is at +0x560 (capacity), +0x564 (count), +0x568 (pointer).

## 1. Where it is

| What | Value | Mark |
|---|---|---|
| The table | **a global object at RVA 0x9ab3020** (in .data, past the file's stored bytes, so it starts as zeros). Built by the static initializer fn 0x5978850: vtable 0x6187bb0 written at 0x9ab3020 | M: fn 0x5978850 (0x5978881) |
| Code that names it directly | 39 rip-relative references, e.g. fn 0x5389e0 calls its update method via `[table]+0x18`; fn 0x1dbc550 hands it as the context of the silent-add request | M |
| Context of the gamepad registration | **the table itself** (0x9ab3020, no offset). fn 0x59257e0 is the table's vtable +0x8 method: rsi = this; RegisterDeviceCallback(input, device 0, kind 0x40000, status filter 1, enumeration 2, **context rsi**, callback fn 0x2211cc0, token at this+0x558) | M: 0x5925849 stores rsi as the context argument |
| Context of the user-change registration | also the table (rdx = rsi at 0x5925824); token at +0x550; task queue from global 0x71b90a0 | M |
| Lock | +0x5d0 (0x9ab35f0); held by the update pass, the device callback, the user re-sort, the +0x661 setter | M: fn 0x539470, 0x2211da0, 0x2212190, 0x1f67650 |

## 2. The eight slots

| What | Value | Mark |
|---|---|---|
| Stride | 0xa0 | M: fn 0x5925920, fn 0x59259e0 |
| Live group, slots 0..3 | +0x28, +0xc8, +0x168, +0x208 (slot n = +0x28 + n*0xa0) | M: fn 0x5925920, fn 0x539470, fn 0x6aeb00 |
| Copy group, slots 0..3 | +0x2a8, +0x348, +0x3e8, +0x488 (slot n = +0x2a8 + n*0xa0) | M: same |
| Direction | each update pass (fn 0x539470): if live slot n's +0x9c or +0x9d byte is set, it is copied into copy slot n (user, controller list, +0x78 block), both marks cleared; if +0x9c was set an event is raised (fn 0x58f96e0) | M |
| Slot index | dword at slot+0x98 (0..3; -1 at build) | M: fn 0x59259c0, fn 0x5978850 |
| Extra slots (more players) | list at +0x5b8: capacity dword +0x5b8, count dword +0x5bc, pointer +0x5c0 to slots of 0xa0 bytes; reserved to 4 at registration | M: fn 0x59259e0, fn 0x2211520 |

## 3. Inside one slot (0xa0 bytes)

| Offset | What | Mark |
|---|---|---|
| +0x00 | vtable 0x6188990 (its +0x18 = "has a user" = slot+0x08 != 0) | M: fn 0x5978850, fn 0x6aec00 |
| +0x08 | **user handle** (qword). **No user = 0** | M: fn 0x6aec00 -> fn 0x299090 (test, setne); fn 0x5bb5390 reads 0x9ab3050 |
| +0x10 | the user's id (qword, XUser +0x58) | M: fn 0x5abc920 -> fn 0x5abc960; I for the name |
| +0x18 | the user's local number (qword, XUser +0x48) | M: fn 0x5abc990; I for the name |
| +0x20 | controller list: capacity, **32-bit** | M: build writes 1 (0x59788c6) |
| +0x24 | controller list: **count, 32-bit** | M: `cmp dword [table+0x4c], 0` (fn 0x6aeb00), fn 0x2211630 |
| +0x28 | controller list: **pointer** to records (at build it points to +0x30, room for one record inside the slot) | M: fn 0x2211630, 0x59788bf |
| +0x30..+0x77 | inline room for one controller record | M: build; I that it is only room |
| +0x78 | 32-byte block: the device id this slot remembers (a returning controller is matched against it) | M: fn 0x2211f80 compares a record with slot+0x78; I for "remembers" |
| +0x9c | byte: "user changed" mark (set when a user is put in) | M: fn 0x2211280 |
| +0x9d | byte: "controller changed" mark (set when a controller is put in) | M: fn 0x22115f0 |

Controller record (0x48 bytes): +0x00 32-byte device id (copied from the device info +0x20; by the public
GameInputDeviceInfo layout that is deviceId - I), **+0x20 the input device pointer** (AddRef'd), +0x28 a lock word
(0xffffffff00000000 at start), +0x30 = 0x7f, +0x38 = 0, +0x44 = 0x3e8. M: fn 0x2211d10, fn 0x2211310, fn 0x2211b40.

## 4. The "no owner" list

capacity **dword +0x560** (1 at build), count **dword +0x564**, pointer **+0x568** (at build -> +0x570, room for one
record inside the table). Entries are **records of the same 0x48 bytes** (not pointers). M: fn 0x5978850 (0x5978a46,
0x5978a4d), fn 0x2212090 (search), fn 0x2211f50 (adds via fn 0x22116b0 at +0x560), fn 0x6aeb00 passes count and
pointer to fn 0x6aece0, which steps 0x48.

## 5. The flags

| Offset | Width | Start value | Who writes / reads | Mark |
|---|---|---|---|---|
| +0x660 | byte | 0 (never written by code that names the table; writes through a this-pointer not excluded) | read: fn 0x5bb5390, 0x2211ea0, 0x2212200, 0x2212930, 0x2212310 | M |
| +0x661 | byte | **1** (fn 0x5978850, 0x5978ab1) | written each pass by fn 0x1f67650 (from fn 0x85e860, called in fn 0x22347d0 right after the input update): value = not(fn 0x41e8c0(...)), only when fn 0x118b50 and fn 0x25ec80 say yes. Meaning not established | M |
| +0x662 | byte | 0 | cleared at registration (fn 0x59257e0), read by fn 0x2afef80 | M |
| +0x5c8 | dword | 0 | user-check timer in fn 0x539470 | M |
| +0x5f4 | dword | 0 | tick of the last user put in (fn 0x2212200) | M |

## 6. The binder fn 0x6aeb00

- Target slot (M, fn 0x6aeb00): the first live slot that has a user and no controller; if no live slot has a user,
  slot 0 when it has no controller. No target: it returns **without reading anything**.
- Then it reads only the controllers in the "no owner" list (fn 0x6aece0), one current reading each
  (GetCurrentReading, input +0x20) and its gamepad state:
  - **+0x661 set** (the start value): bind the first controller whose current reading has **any button held**
    (buttons != 0). No earlier reading is asked.
  - +0x661 clear: also the reading before it (input +0x30) is asked; bind if the buttons **differ** from that earlier
    reading **and** the current buttons, leaving out bit 0x20 (Y in the public list), are zero.
  - Bound: the controller is taken out of every list (fn 0x2211520) and put into the target slot (fn 0x22115f0,
    mark +0x9d). M.
- A new controller (device callback, fn 0x2211ea0): with both flags clear it goes straight into slot 0 when slot 0
  has a user and no controller; otherwise into a slot whose +0x78 matches it; otherwise into the "no owner" list. M.
- Who calls it (M): fn 0x6aeb00 <- fn 0x539470 (the table's vtable +0x18, always calls the binder, no skipping
  condition) <- fn 0x5389e0 (the only call site that names the table; takes lock 0x7451410) <- fn 0x22347d0 <-
  three: fn 0x22347a0 (address taken in fn 0x5b47630), fn 0x22349b0 (via fn 0x2234970, address taken in fn 0x2234900),
  and fn 0x2257700. fn 0x2257700 runs only while bit 0 of byte 0x7453ed4 is set, and waits (Sleep 1 in a loop) until
  the program's tick (fn 0x4e4ba80) has moved past 0x7453ecc: one pass per tick. It is reached through
  fn 0x11f740 <- fn 0x4fd1ad0 <- fn 0x4fd1ab0, which five places hand on as a callback (fn 0x1b50740, 0x21b7a40,
  0x22571e0, 0x2257da0, 0x2257e00 -> fn 0x4dd57c0).
- **Not established:** which of the three roads runs in a run, and so how often. What the code does show limits the
  readings: no reading without a target slot, and only owner-less controllers are read. I: run 17:06 has no call of
  input +0x30 at all, which fits +0x661 staying set; and its first gamepad reading came at 13.9 s, though the
  controller was reported at 2.4 s, which fits the update not running before then.

## 7. Which slot gets the silently added user

M: the result callback fn 0x2219490 calls fn 0x2212190(table, user, event 0, 0) -> fn 0x2212200. With +0x660 = 0
(start value): -> fn 0x2212930 -> if no slot holds this user yet (fn 0x5ba7a50) -> fn 0x22129a0(table, **live slot 0
(+0x28)**, user): slot 0's controllers are kept aside, its old user moved, the user stored at slot+0x08 and +0x9c
set (fn 0x2211280), and the controllers put back. So: **live slot 0**, then copied to copy slot 0 (+0x2a8) on the
next pass. With +0x660 = 1 the user would instead go to the first live slot whose +0x08 is 0. Not read: fn 0x5ba7a50,
fn 0x22124f0, fn 0x2212810.

Note for the reader in the weave: the table's own lock is +0x5d0; reading without it can catch a slot halfway
through a change (I). Reading, not locking, keeps the program's timing as it is.
