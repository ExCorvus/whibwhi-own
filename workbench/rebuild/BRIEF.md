# Brief for the read-only comparison helpers (2026-11-28)

Project: E:\whiwhi. A "weave" (folder E:\whiwhi\weave, C++17) runs an unmodified Windows-console program on a PC.
The documents in E:\whiwhi\docs\exe-map\ and E:\whiwhi\docs\console-libs\ are "the map": what the program itself
does and asks for, read from its executable. The owner wants the whole weave rebuilt exactly according to the map.
Your job is ONE area: lay the map and the weave's code side by side and write down, with exact sources, where they
agree and where they do not.

## Hard rules
- READ ONLY. Do not edit, create or delete anything except your one output file. Do not run builds, tests, scripts,
  the program, or anything that uses the GPU or the network. Do not use git commands that change anything.
- Never open, read or list C:\XboxGames\ (the program's folder). You do not need it: compare documents with code.
- Do not open other OpenCode sessions or the database under C:\Users\<user>\.local\share\opencode.
- Do not use leaked development kits or any confidential material, and do not search the web for them.
- Do not fix, propose code, or design anything. Only compare and report.
- Wording: say "the program" (not "the game asks / the weave answers" as two parties). Say "Windows console" for the
  machine the program was made for, never plain "console" as a label.
- Read also E:\whiwhi\docs\INDEX.md and the FINDINGS.md entries it points to for your area: the map can be OUT OF
  DATE, and a newer FINDINGS entry wins over an older map page. Say so when you see it.

## For every point of the map in your area, one entry:
- **Map says:** what the program does / expects (document + line numbers).
- **Weave does:** what the code does at that point (file + line numbers, function name).
- **Verdict**, exactly one of:
  - MATCH - the weave does what the map says.
  - OWN DESIGN - the weave does something the map does not describe (its own choice, invention, extra layer,
    a "stated choice" in a comment). Quote the comment if there is one.
  - MISSING - the map describes something the weave does not answer at all (or answers "not implemented").
  - MAP OUTDATED - a newer FINDINGS entry contradicts the map page (name both).
  - UNCLEAR - cannot tell from documents and code; say what would be needed.
- Keep each entry short (2-5 lines). No long code quotes (at most one line).

## Also list at the end
- Code in your area that the map does not mention at all (whole functions/namespaces), each with a one-line
  description and file + line.
- Measurement-only code (logging, counting, rings) separately: it is not an answer to the program.

## Output
Write ONE markdown file (path given in your task). Start it with a 5-line summary: counts of MATCH / OWN DESIGN /
MISSING / MAP OUTDATED / UNCLEAR, and the three most important findings. Then reply with only the file path and
the summary.
