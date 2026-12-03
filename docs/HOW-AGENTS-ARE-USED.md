# How and for what agents are used here

ExCorvus, 2026-11-30: "i want to make it visible how and for what i use agents".

This project is ExCorvus's. She works on it together with AI agents, run in [OpenCode](https://opencode.ai). The
agents attach the program's calls to their correct answers, write the weave's code and keep the record; ExCorvus
decides. Every agent works under the same rules as a person ([AGENTS.md](../AGENTS.md), rewritten by ExCorvus's
word on 2026-11-30). Who found what is recorded in [ATTRIBUTION.md](../ATTRIBUTION.md).

## Who does what

- **ExCorvus** decides what the project is, every exception to a rule, and everything that is shown in public. She
  starts the program in her own installation herself and plays it with a real controller. Only her eyes say what is
  on the screen; a log line cannot.
- **The coordinating agent** works in one long session. It attaches the program's calls to their correct answers,
  writes the weave's code and builds it, puts it into her installation, saves to GitHub one file per commit, and
  keeps the record: [FINDINGS.md](../FINDINGS.md) (dated) and [docs/SEQUENCE.md](SEQUENCE.md) (the start-up as one
  sequence). It starts the program in her installation only when she says so.
- **The planner** ([`.opencode/agents/planner.md`](../.opencode/agents/planner.md)) writes the plan for one step. It
  reads the record and the program file, may write and run scripts for its research, and writes its plan into the
  coordinating agent's working folder. It cannot change the repository, build, start the program or save to GitHub.
- **A second reader** can be asked to check a plan against the record and the program file. It reads only.
- **Other helpers** are sent now and then for a larger reading or to review a night's work. They read only.

The planner and the readers run on Claude Opus (Anthropic). Helpers never start the program, never use the graphics
card and never save to GitHub. They start with a fresh memory each time, so they read from the record and the
program file, not from the coordinating agent's memory of a long session, which is compressed again and again.
The agents' working notes and memory stay on ExCorvus's PC; what is measured goes into FINDINGS.md.

## The order of a step

Since 2026-11-30 (ExCorvus: "rewrite the entire rules"; "i don't want to test if it is, i want to see it"):

1. A few plain words: which call of the program gets attached to which answer, and where the weave sits in it. The
   planner may write them.
2. ExCorvus says yes.
3. The coordinating agent builds it, puts it into her installation and saves it to GitHub.
4. ExCorvus starts the program in her installation and sees it.

## What the agents are for, and what not

For: attaching each of the program's calls to its correct answer, keeping the record exact, and writing the weave,
which answers what the program asks wherever neither Windows nor the installation has an answer of its own.

Not for: deciding what the project is or what is public; judging the screen; changing the program's own checks;
"fixing" an error so that it disappears (see [CODEWEB-THEORY.md](CODEWEB-THEORY.md), "Working with AI assistants").
When an agent has written a guess as a measurement, the record says so and corrects it. Rule 13 of AGENTS.md tells
how an agent deleted the old exe map instead of stopping to read it.
