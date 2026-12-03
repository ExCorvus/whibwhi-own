# Port start 16:26:11, 2026-12-03 (started and watched by the agent, ended by ExCorvus)

d3d12core of vkd3d-xbox 26ed7ff5: the door follows a 64-bit move of a literal word (a sampler built in the code).

**How it ended, written first:** the log's last line was written at 16:29:37, about 3 min 26 s after the start.
Windows recorded no application fault for it.

- **The sampler stops at 13 s are gone:** "a sampler that comes from no sampler table" with opcode 36: 35 lines at
  16:14, none here.
- **The door:** 65,441 written, 95 stopped (16:14: 65,431 and 105).
- **The first call of the start not answered in full:** device slot 67, first asked at 12.3 s; its shaders now stop
  at a lane permute across 16 lanes (v_permlane16, VOP3 opcode 887), which the sampler stop hid before.
- **The screen:** black at about 20 s, 45 s and 1:30.

Files: weave-log.txt (the PC account's name replaced by <user>).
