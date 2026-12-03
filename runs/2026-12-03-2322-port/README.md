# Port start 23:22:06, 2026-12-03 (the weave decluttered; started and watched by the agent)

The port as in 22:44, with the decluttered weave: `d3d12_xs.dll` (sha256 01ab7db210362e9c...) and `xmem.dll`
(9e408d232400256b...). What was taken out is in FINDINGS.md, "the weave decluttered".

**How it ended, written first:** at 131.404 s the weave's log ends with the head of a fault line; the rest of the
fault report was not written. Windows' error reporting listed LiveKernelEvent reports of codes 141, 117 and a1000001
at 23:24:24-25, and an application crash of the port's package (MoAppCrash) at 23:24:24 and 23:24:26. No "device
lost" line of the graphics library this time. By about 130 s the desktop was back with a black background. The
machine kept running. Not read further (rules A and B).

- **The pool:** open on the PC device as 2 heaps of at most 2 GiB; no line about maxBufferSize.
- **Gone from the log:** the video look and the shader store.
- The screen (the agent's screenshots): black at about 30 s and 60 s; dark at about 75 s; at about 85 s the intro's
  painted picture with its flamingos; at about 95 s and 110 s the loading screen with its picture; then the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
