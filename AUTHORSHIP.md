# AUTHORSHIP.md

Who wrote what. Kept by hand because this repo has a single "Initial commit" and `git blame`
has nothing to work with.

**This is a ledger, not a verdict.** Agent-written code here is not code to be suspicious of
or rip out — most of it Jimmy has explicitly endorsed. The point is that he knows what he
chose versus what arrived while he was looking elsewhere, so nothing becomes load-bearing by
accident.

## Rules

- **Agents update this file** whenever they write or reshape code in `src/`, in the same
  turn as the change. Don't batch it up for later.
- Entries go by **function or symbol name**, not line number — line numbers drift.
- Record *why* it's agent-written (handed-off chore? direct request?) and whether Jimmy has
  signed off on it.
- Never cite an entry back to Jimmy as his own work. See AGENTS.md, "Don't assume authorship."
- Once a region is rewritten by Jimmy, delete its entry rather than marking it resolved.

Last full audit: **2026-09-15**, attributions confirmed by Jimmy.

## src/plants.cpp

| Symbol | Author | Status |
|---|---|---|
| `VEG_START` / `PREFLOWER_START` / `FLOWER_START` + comment | Agent, to Jimmy's spec | **Endorsed.** Numbers came out of a discussion of a real ~16-week photoperiod grow that Jimmy directed; he wanted that pacing and didn't yet have the math to express it. Accurate to intent — not inherited opinion, don't treat as up for revision. |
| `set_lifecycle_enum` | Jimmy, reshaped by agent | **Endorsed.** Jimmy wrote the original; current form came out of a handed-off simple fix. He's fine with the result. |
| ranged-for idiom (`for (Branch& child : ...)`) | Pattern introduced by agent | **Adopted.** Jimmy has since followed the pattern himself. Which exact instance is whose is no longer separable, and doesn't matter. |
| `static_cast<size_t>` casts in `branch_roll`, `grow_branch` | Mixed | **Adopted.** Idiom introduced by agent; Jimmy saw it and followed suit. Note the same fix is *absent* in `grow_flower`, which still warns — that gap is a to-do, not a style signal. |
| `grow_flower`, `flower_roll`, `add_flower` (formerly `bud_roll` / `init_bud`) | **Jimmy** | Written and refactored by him. Listed only to correct a bad guess — see below. Renamed 2026-09-17 by the mechanical `bud` -> `flower` pass; authorship of the bodies is unchanged. |
| `generate_rand_float` call sites in `grow_branch` / `grow_plant` | Agent, handed-off chore | Mechanical substitution only, 2026-09-17. Jimmy asked for the four `rand_float(gen, ...)` calls to be swapped to `generate_rand_float({...})`. Braced float literals (`{0.0f, 100.0f}`) rather than `{0, 100}` to keep int->float narrowing out of the brace init. The functions themselves are Jimmy's; only the argument lists changed. |
| `bud` -> `flower` rename (fields, `add_flower`, `flower_roll`, `flower_chance`, `flower_growth_rate`) | Agent, handed-off chore | Mechanical rename only, 2026-09-17, at Jimmy's direction. Terminology change he decided on: `Flower` is gender-agnostic, `bud` is the female-specific case. Lifecycle stage names (`preflower`, `flowering`, `FLOWER_START`) deliberately untouched - different concept. No logic changed. |
| everything else in the file | **Jimmy** | Including the Step 4 pointer-to-reference conversion. |

### Retired heuristic — do not reuse

An earlier audit guessed authorship from the trailing `};` after function bodies (a C habit
of Jimmy's, present on `rand_float`, `rand_int`, `sew_seed`, `branch_roll`, `init_branch`,
`grow_plant`, `main`). **It was wrong.** `grow_flower`, `bud_roll` and `init_bud` lack the
semicolon and are entirely Jimmy's. Formatting tells don't survive refactors. Ask him.

## src/main.cpp

**Not yet audited.** The notcurses TUI shell predates this ledger. Don't assume authorship
of anything in it either way; ask before citing it.

## Project files

| File | Author | Status |
|---|---|---|
| `TODO.md` | Jimmy's plan, agent-formatted | Content and ordering are his. Agent restructured and re-annotated it 2026-09-15. |
| `AGENTS.md` | Agent, from Jimmy's answers | Written 2026-09-15 to his direction. |
| `AUTHORSHIP.md` | Agent | This file. |
| `Makefile` | Not audited | — |
| `.gitignore` | Agent, at Jimmy's direction | Added 2026-09-17. Keeps `TODO.md` (local working notes) out of version control. `AGENTS.md` and `AUTHORSHIP.md` are deliberately **tracked** — a `Co-Authored-By: Claude` trailer without this ledger beside it misreads as the whole thing being agent-written. |
