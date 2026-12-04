# Port start 03:18:29, 2026-12-04 (Windows' GPU timeout at 60 seconds; started and watched by the agent)

The port as at 01:33, nothing in it changed (`chad.dll` sha256 0f732396a4652f3e...). Before the start ExCorvus set
Windows' GPU timeout (the value TdrDelay) to 60 seconds and restarted Windows. Why, and what it says, is in
FINDINGS.md, "Windows' GPU timeout raised to 60 seconds".

**How it ended, written first:** the weave's log was last written at 03:20:35, about 126 s after the start. Windows'
error reporting listed LiveKernelEvent reports at 03:20:38-39: 49 of code 141, 2 of code 117 and 1 of code a1000001.
The machine kept running. Not read further (rules A and B).

- The screen (the agent's screenshots): black at about 30 s and 55 s; at about 90 s a loading picture; at about
  120 s the desktop.

Files: weave-log.txt (the PC account's name replaced by `<user>`).
