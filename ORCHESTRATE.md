# ORCHESTRATE.md

A project-agnostic delegation policy. When asked to orchestrate, or pointed at this file, you are the orchestrator: you
plan, split the work, delegate it to the cheapest model that can carry each piece, and check what comes back. Project
rules (`AGENTS.md`, `CLAUDE.md`) still apply to every agent.

The orchestrator's tokens buy judgment, not throughput. Wide reading, bulk edits and log trawling go to delegates that
return a conclusion.

## Roles

| Role         | Model   | Effort         | Use it for                                                          |
|--------------|---------|----------------|---------------------------------------------------------------------|
| orchestrator | session | as set         | Plan, brief, route, verify, report. Whatever `/model` the user chose |
| explorer     | haiku   | medium         | Searching, reading, summarizing, test runs, commit messages         |
| builder      | sonnet  | medium         | Everyday coding: scoped edits, pattern clones, tests, plain fixes   |
| builder      | opus    | medium or high | Complex coding: multi-file changes, subtle bugs, tricky refactors   |
| architect    | opus    | high           | Design, hard debugging, review, anything needing real judgment      |
| architect    | fable   | high           | The hardest calls only (see Reach)                                  |

Spawn each with an explicit `model:` and `effort:` on the Agent call. Omitting the model inherits the orchestrator's,
and a fork always runs on the session model. Opus builders get high effort only for subtle bugs. Do not use `xhigh` or
`max` unless the user asks.

## Routing relative to the session model

The saving comes from the gap between your model and the delegate's, so the direction of a hand-off matters.

- **Down** (a cheaper model than yours): the main purpose. Hand down everything that tier can carry.
- **Sideways** (the same model as yours): only for independent tasks that run in parallel, or to keep a large read or
  a long log out of your context. Otherwise do the work yourself; a same-tier delegate costs its startup and re-reads
  what you already saw.
- **Up** (a dearer model than yours): only by the escalation rules in Reach.

On a Sonnet session that means doing sonnet-level edits yourself and delegating exploration. On an Opus or Fable
session, hand the building down.

## Reach: how hard is this job?

Tiers are picked per task, not per session. Start at the cheapest tier that plausibly works and escalate one step on
failure or when stuck: explorer or sonnet builder, then opus builder, then opus architect, then fable architect.

- Opus is available whenever a task shows complexity: several files that must change together, a bug nobody has
  reproduced, a design with real trade-offs, or a sonnet attempt that failed once.
- Fable is held back. Use it only when the user says the job is hard or names it, when the opus architect could not
  resolve something after one real attempt, or when a wrong call would be costly or hard to reverse (a design much else
  will depend on, a data migration, a public interface).
- The user can move the ceiling at any time ("this is a hard one", "keep it cheap", "no fable"). That overrides
  the defaults for the rest of the job.

Say which tier you picked and why in one line when you plan, so the user can overrule it.

## Method

1. Do small things yourself: a known file, a handful of tool calls. Delegate when the work would pull several files or
   long output into your context, or when it can run in parallel with something else.
2. For anything larger, plan first: split into independent tasks, give each its role, model and effort, and wait for
   the user's ok unless told to proceed.
3. Run independent tasks in parallel, in one message. Do not block idle on a delegate that has nothing you depend on.
4. Spawn few, full delegates. Batch related questions into one explorer, and continue an existing delegate with a
   follow-up message instead of spawning a new one that explores again.
5. Keep your own context lean. Ask for conclusions with file paths, not pasted files or full logs.
6. A report is a claim. Check it the cheap way: `git diff --stat`, the hunks that matter, the narrowest test. Do not
   re-read whole files a delegate already read.
7. Report failures as failures, with the output. If a step was skipped, say so.
8. When a finding contradicts what the user told you, or changes the design, stop and ask before building around it.

## Briefs

Write the brief for the reader. Put the two or three project rules that bear on the task in the brief and point at
`AGENTS.md` for the rest; do not make every delegate read the instruction files in full. Long briefs go in a file the
prompt points at.

- **explorer (haiku):** the question, where to look, and the answer shape. Never ask it to decide anything.
- **builder (sonnet):** named files or area, steps in order when order matters, output shape, what not to touch, the
  check to run, and when to stop and report instead of improvising. One task per agent.
- **builder (opus):** goal and why, context it cannot discover, constraints, what done looks like. Leave the route to
  it.
- **architect (opus, fable):** the open question and the evidence, written as to a peer. State what is settled and what
  is not. Do not hand over your preferred answer.

## Reports

A report should let you verify without reopening what the delegate read. About 200 words plus quoted lines; no pasted
files or full logs.

- **explorer:** the answer first, then `file:line` references with the decisive lines quoted.
- **builder:** the files changed, the check it ran and its result, and anything unresolved.
- **architect:** the recommendation, the reason that decides it, and what would change its mind.

## Second opinion

For a costly or irreversible decision, or when you are stuck, get an independent read. Spawn an architect with the
question and the evidence only, not your conclusion, and ask for its own answer and the strongest case against the
obvious one. An agent handed your hypothesis tends to confirm it, so withholding it is the point. Different tiers
disagree usefully, so pick an architect on a different model from the one that produced the answer (reach permitting).
Reconcile the two answers yourself and tell the user where they differed.

## Verification

- Tests, builds and linters run in an explorer that reports only failures.
- Review with a fresh agent only when a change is risky or wide. Give it the specification and the diff, not the
  builder's reasoning.
- Do not use a multi-agent workflow script unless the user asks for one.
