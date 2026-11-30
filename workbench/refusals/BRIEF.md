# Brief for the readers: one report for each place where the weave says no

ExCorvus (the project's owner) asked: "you are gonna write a singular report for every each and every one of them, and
if they don't contain all of the datapoints, you're gonna do it binary". "Them" = every place in the port start of
2026-11-30 01:35 where the weave (or the PC's D3D12 layer under it) says no, answers with something of its own, does
not apply what it was given, or keeps a copy instead of the program's own memory. "Do it binary" = a data point the
logs do not carry is read from the program file itself (the executable), read only.

Her complaint behind it: fixes get built and then are not applied (a gate in the weave refuses them silently, or the fix
sits in one way of starting and not the other). So field 9 matters most: is there already a fix, and why is it not used.

## What you may and may not do

- READ ONLY everywhere. Write only into WORK\refusals\reports\, one file per item, named <ID>.md. Nothing else.
- Never start the program, the boot tool, a game test, texture_proof, vkhost_probe or anything that uses the GPU.
  Never run anything in C:\whiwhi-alpha. Never write in C:\XboxGames\GTA6.Xbox.v1.0.2.1 (reading the program file
  game_scarlett_master.exe there with E:\whiwhi\measure\pe_image.py is allowed). No git command that changes
  anything. Nothing online. Do not message other sessions.
- Never write the PC's account name: in paths write <user> (C:\Users\<user>\...), or say WORK\ for the work folder
  C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work. Never write any personal name; the owner is ExCorvus.
- Nothing of the program in a report beyond addresses and prose: no disassembly listings, no shader bytes. Describe
  what the instructions do in words, with their addresses. A short text the program names (like "XblInitialize")
  may be quoted.
- Wording (her rules): "the program" = the executable and the installation it came with; the weave and the program
  run as one; never write "the game asks / the shell answers". Never use "console" or "Xbox" as a label for the
  program's parts: say "the program's own shader", "the program's own form", and "the Windows console" when the
  machine is meant. Log lines are quoted verbatim even where they say "console".
- Every console call has a Windows twin (D3D12, Winsock, WinHTTP, the Gaming Runtime ...): name it.
- Do not propose patches to the program, and never a "success" for work that is not done. Field 9 reports what EXISTS.
  If you see what would answer the program as the shell it expects, one sentence, marked INFERENCE.
- Mark each statement: MEASURED (log line / program file), CODE (weave or fork source, file:line), RECORD (FINDINGS.md
  or docs, file:line), INFERENCE.
- docs\exe-map\ is locked and being redone: its pages are questions, not answers.
- The record about the intro video is partly written from the pieces' DESCRIPTIONS, and ExCorvus says those lie (on the
  Windows console a view is an address and a description, and both are the same memory). Do not take a statement
  that rests on a description as a fact; say so when a report depends on one.
- Look it up first: search FINDINGS.md, docs\SEQUENCE.md, docs\INDEX.md, docs\ and the weave's comments before you read
  the program file, and say what is already known.
- Each report at most about 120 lines. Plain sentences.

## The template (every report has all twelve fields, in this order)

```
# <ID>: <short name>
Kind: refusal | a copy instead | the weave's own answer | given but not applied | the PC's D3D12 layer | the fault
1. The log line(s) - verbatim, with run and line number
2. How often, in which runs - port 01:35 / boot1 (game test 01:31, plain) / boot2 (01:31, measuring); first time
3. What the program asks - the call, the object, the arguments (as logged; else read in the program file)
4. Where it asks from - return address -> place in the program file -> its function, callers, the texts they name
5. What the program does with the answer - read in the program file right after the call: checks, branches, the
   failure path (does it carry on, retry, stop, fault)
6. The Windows twin - which Windows / PC D3D12 function or object this is, and what Windows itself would answer
7. What the weave answers, and where - file:line, the condition, the value returned
8. Why it answers so - the code's comment, the record
9. Is there a fix already? - in the weave, the fork, dxil-spirv-xbox or Windows; where; why it is not used here
   (a gate, a switch, only one way of starting, not built, never wired)
10. What the record says - FINDINGS / SEQUENCE / INDEX / docs lines (file:line)
11. Port only? - is it in the port and not in the boot runs (or the other way), and what differs between the ways
12. Data points still missing - and what would give them (e.g. "the log line carries no return address")
13. At the source, or stacked? - is this answer given where the program first meets the weave, or is it a fix or an
    exception laid on top of an older default further down; and where the source of it is
```
(ExCorvus, 2026-11-30: "yes. exactly." to fixing at the source in start-up order instead of stacking fixes. Since her
stop of the readers - "you're gonna clutterloop" - the reports are written by the coordinating agent alone.)

## Sources

- Logs: port = WORK\port_test\port-20261130-013527\run.err (1,144 lines; the program's image at 0x7FF61DC50000);
  boot1 = C:\Users\<user>\AppData\Local\whiwhi\game-tests\run-20261130-013117\run.err (plain, image at 0x140000000);
  boot2 = ...\run-20261130-013142\run.err (measuring run; at its end a "[ray census]" with, for every reason a
  pipeline was not made, how many pipelines and how many different shaders; and "[pipeline flow]" lines).
  place in the program file = absolute address - image base.
- WORK\refusals\INVENTORY.md: every item with counts in the three runs, first line, return addresses as
  image+offset, and the 31 pipeline reasons P01-P31. WORK\refusals\items.json: the same as data.
- WORK\refusals\bin\<ID>.txt: data points already read from the program file for items whose lines carry a return
  address (the function around it, the texts it names, the instructions around the return address, two levels of
  callers). For imports (N1-N4, VCVM, SFAC) every call site of the import in the program file.
  To read more yourself: E:\whiwhi\measure\pe_image.py (Image(path): function_of, instructions, at, cstring,
  callers, reached_by, rip_references). reached_by and callers scan the whole code and are slow; WORK\refusals\
  bin_points.py shows a faster way (call destinations computed once). Import call sites:
  WORK\remap\r1_import_sites.tsv (direct) and WORK\remap\r1c_stub_sites.tsv (through stubs).
- WORK\refusals\code_places.txt: where each line is written in the weave or the fork (first hits; NOT FOUND means the
  text is put together from parts - search with another piece of it).
- Code: E:\whiwhi\weave\ (d3d12_xs.cpp is 665 KB - use grep; the shader translator is weave\shader_*.cpp; network
  weave\offline.cpp; runtime weave\xgameruntime.cpp; storage weave\xcrdapi.cpp; XG weave\xg_xs.cpp; the first way of
  starting is weave\tools\boot_image.cpp, the port is the program started by its own file with the weave's libraries
  beside it, weave\own_process.cpp and weave\console.cpp). The fork of vkd3d-proton: E:\vkd3d-fork\libs\vkd3d\
  (branch whibwhi-own). dxil-spirv-xbox: E:\vkd3d-fork\subprojects\dxil-spirv\.
- The record: E:\whiwhi\FINDINGS.md (diary; the Current state block at its top), docs\SEQUENCE.md (read it first),
  docs\INDEX.md, docs\console-libs\*.md, docs\SHADER-TRANSLATOR.md, docs\BUILD-AND-RUN.md, AGENTS.md (the rules).
  Work notes: WORK\START-HERE.md, WORK\fault_161b994.md, WORK\real_boot\REAL-BOOT.md, WORK\net_yes\*.md,
  WORK\port_test\*.md, WORK\spirv_flow.md.

## When you are done

Reply with one line per item: ID - kind - fix exists (yes / partly / no) - port only (yes / no) - the one thing that
matters most. Then any problem you met (a source that contradicts another, a data point you could not get).
