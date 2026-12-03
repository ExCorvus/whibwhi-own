# Port start 17:54:20, 2026-12-03 (started and watched by the agent)

d3d12core of vkd3d-xbox 040ea85e: the door counts a lane read (v_readlane_b32) as a write of its scalar register.

**How it ended, written first:** "[fault] at 219.303 s" in the weave's log: exception 0xc0000005 (a read at
0xffffffffffffffff), the stack words that point into code naming AMD's Vulkan driver amdvlk64.dll. The window closed
and the desktop came back; the PC went on working. No crash note of the program; Windows' application log has no
entry naming the program.

- Device slot 67: 32 asked, 32 on the card.
- Its first "not yet" at 37.6 s, three. The start-register stop of 8d25e84afce69df0 (s12) is gone: the lane read was
  its cause. The same shader now stops one step further, at "a scalar register this door does not carry; code 131",
  the stop f8717eb1ab99e39e already had at 17:42. The other two: a packed 16-bit vector operation, VOP3P opcode 16.
- At 2,048 asked: 320 on the card, 1,728 by the second road.
- The door's first 64 stop lines by reason: 35 a descriptor whose words do not come from one table place; 10 a
  drawing shader reading a scalar register beyond its user registers; 4 a register at the start; 3 a scalar register
  the door does not carry; 3 a buffer access with 16-bit data; 3 an element size the table does not give; 2 a
  sampler from no sampler table; 2 VOP3P opcode 16; 1 a thread number; 1 a typed buffer access by byte address.
- The screen (the agent's screenshots): black at about 30 s and 75 s, an even dark grey at about 2:20, a loading
  artwork at about 3:05, dim and tinted purple, then the desktop. ExCorvus, watching: "it's almost as if these
  shaders light from the outside in".

Files: weave-log.txt (the PC account's name replaced by <user>).
