# Port start 13:50:00, 2026-12-04 (started by ExCorvus, through the package)

The port as at 04:21, nothing changed since: `d3d12_xs.dll` (sha256 541f68f9dea48f96...), `xcrdapi.dll`
(ece9fc8d0107bbfc...).

- **How it was started:** through the package. The log says "Windows knows this process as a package: yes", and
  Windows' own runtime answered the permanent local storage with its object.
- **The start:** asked and answered as in the start of 03:18, in the same order apart from the threads' own timing.
  The calls not answered in full are the same ones: the door's reading stopped 18 times, and the graphics library's
  "Cannot deduce pipeline type" stands 25,479 times, as at 03:18 and 12:21. Apart from rule D's wordings of 04:21, the
  one line of 03:18 that is not in this start is the graphics library's "Failed to MapViewOfFile" for the write file
  of its pipeline cache.
- **How it ended:** the log was last written at 13:53:20, about 200 s in. Windows' error reporting listed
  LiveKernelEvent 141 (49), 117 (2) and a1000001 (1) at 13:53:23-24, then its report of the program's crash, as a
  packaged app, at 13:53:27.
- **Seen:** ExCorvus: "ok i started it correctly, same as before".

Files: weave-log.txt (the PC account's name replaced by `<user>`).
