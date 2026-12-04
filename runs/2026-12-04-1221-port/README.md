# Port start 12:21:09, 2026-12-04 (started by ExCorvus, after the night)

The port as at 04:21, nothing changed since: `d3d12_xs.dll` (sha256 541f68f9dea48f96...), `xcrdapi.dll`
(ece9fc8d0107bbfc...).

- **How it was started:** through the program file, not through the package. The log says "Windows knows this
  process as a package: no (it is started as a program file)". Every start since 2026-12-03 21:34 was made through
  the package (`scripts\start_package.ps1`, or the app's entry in the Start menu). The package is still registered.
- **What that changed in the start:** Windows' own runtime answers the permanent local storage only when it knows
  the package. In this start the weave's own object answered it instead, with a folder in the user's local
  application data, and the title's number was read from `MicrosoftGame.Config`.
- **The rest of the start:** asked and answered as in the start of 03:18, in the same order apart from the threads'
  own timing. The calls that are not answered in full are the same ones (the lines rule D rewords aside).
- **How it ended:** the log was last written at 12:23:29, about 140 s in. Windows' error reporting listed
  LiveKernelEvent 141 (49), 117 (2) and a1000001 (1) at 12:23:33-34, then the program's crash report at 12:23:36.

Files: weave-log.txt (the PC account's name replaced by `<user>`).
