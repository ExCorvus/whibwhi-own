# How and for what agents are used here

ExCorvus, 2026-11-30: "i want to make it visible how and for what i use agents".

This project is ExCorvus's. She works on it together with AI agents, run in [OpenCode](https://opencode.ai). The
agents read the original program, measure, plan and write the weave's code; ExCorvus decides. Every agent works
under the same rules as a person ([AGENTS.md](../AGENTS.md)). Who found what is recorded in
[ATTRIBUTION.md](../ATTRIBUTION.md).

## Who does what

- **ExCorvus** decides what the project is, every exception to a rule, and everything that is shown in public. She
  starts the program in her own installation herself and plays it with a real controller. Only her eyes say what is
  on the screen; a log line cannot.
- **The coordinating agent** works in one long session. It reads the original program file and measures, writes the
  weave's code and builds it, runs the game test (one run at a time, with its window on her screen), saves to GitHub
  one file per commit, and keeps the record: [FINDINGS.md](../FINDINGS.md) (dated) and
  [docs/SEQUENCE.md](SEQUENCE.md) (the start-up as one sequence). It starts the program in her installation only
  when she says so.
- **The planner** ([`.opencode/agents/planner.md`](../.opencode/agents/planner.md)) writes the plan for one step. It
  reads the record and the program file, may write and run scripts for its research, and writes its plan into the
  coordinating agent's working folder. It cannot change the repository, build, start the program or save to GitHub.
- **The second reader** checks a plan against the record and the program file before anything is built, and answers
  "go", "go with changes" or "stop". It reads only.
- **Other helpers** are sent now and then for a larger reading or to review a night's work. They read only.

The planner and the readers run on Claude Opus (Anthropic). Helpers never start the program, never use the graphics
card and never save to GitHub. They start with a fresh memory each time, so they read from the record and the
program file, not from the coordinating agent's memory of a long session, which is compressed again and again.
The agents' working notes and memory stay on ExCorvus's PC; what is measured goes into FINDINGS.md.

## The order of a step

1. The planner writes the plan: what the program does, told as pushes (who writes, copies or reads what, and when);
   where the weave sits in it; what changes, file by file; what may follow; how it is tested; what stays unknown.
   Each statement says whether it was measured, read in our code, taken from our notes, or is a guess.
2. The second reader checks it.
3. ExCorvus reads it in plain words and says yes.
4. The coordinating agent builds it, runs the game test and saves it, and ExCorvus starts the program in her
   installation.

## What the agents are for, and what not

For: reading what the program itself does, measuring it, keeping the record exact, and writing the weave, which
answers what the program asks wherever Windows has no answer of its own.

Not for: deciding what the project is or what is public; judging the screen; changing the program's own checks;
"fixing" an error so that it disappears (see [CODEWEB-THEORY.md](CODEWEB-THEORY.md), "Working with AI assistants").
When an agent has written a guess as a measurement, the record says so and corrects it. Rule 13 of AGENTS.md tells
how an agent deleted the old exe map instead of stopping to read it.
