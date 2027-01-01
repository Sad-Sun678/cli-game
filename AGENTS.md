# AGENTS.md — cli-game

Read this before touching anything in this repo.

## What this is

A text-based grow/dealer sim in the spirit of Schedule I / Drug Dealer Simulator.
This repo is the **MVP / vertical slice**: prove the systems are actually *fun* in a
2D terminal UI before committing to a 3D build. Marijuana is the focus for now; other
products may show up later, so don't hardcode assumptions that only hold for one plant.

One entry point, `src/main.cpp` — the notcurses TUI (player, menu bar, render loop).
Headers are grouped into folders under `src/` (2026-12-14) and included with the folder,
e.g. `#include <drying/amount_spinner.h>`. `game_manager.h` and `debug.h` stay in `src/`.

- `sim/` — game logic with no rendering; must stay notcurses-free for the 3D build.
  - `sim/plants.h` — the plant growth simulation. Was a standalone stdout binary until
    2026-09-22; now wired into `main`.
  - `sim/player.h` — player / inventory / wallet, in progress.
  - `sim/economy.h` — `Shop` / `ShopInventory` and pricing.
- `ui/` — UI code split out of `main.cpp` 2026-10-05, header-only, in include order:
  `ui_types.h` (shared enums, `CellPosition`, `Size`, `UiInteractable`) → `garden/garden.h` →
  `dialog.h` → `ui_manager.h` (`UiManager` + garden/dialog glue) → `game_manager.h` (in
  `src/`; `GameManager`: `UiManager` + `Player`) → `click_input.h`
  (hit-testing → `ClickIntent`) and `button_bindings.h` (`ButtonBinding` system). Also
  `nav_cluster.h`, `stat_panel.h`, `terminal.h`.
- `garden/` — `garden.h`, `plot_info_display.h` (the plot info menu), `seed_selector.h`,
  `garden_screen.h`.
- `shop/` — split 2026-11-13: `increment_options.h` (step-size buttons, shared) →
  `sell_cluster.h` and `buy_cluster.h` → `shop_screen.h` (`ShopCluster`, `ShopScreen`,
  init, and the sell-side draws). Also `inventory_display.h`.
- `drying/` — split 2026-12-14: `drying_layout.h` (every layout struct, shared) →
  `drying_rack.h` → `drop_down_menu.h`, `amount_spinner.h` (includes `drying_rack.h`) and
  `slot_contents.h` → `drying_screen.h` (`DryingScreen`, the fill popup, setup and drawing) →
  `drying_on_clicks.h` (what happens when something on the screen is clicked). Widget headers
  come before `DryingScreen` exists, so a function that takes the whole screen has to go in
  `drying_screen.h` or `drying_on_clicks.h`.

`~/Cpp/weed` is a **separate, unrelated project** — an SDL3 prototype that helped spawn
this idea. Do not read it for reference, edit it, or try to reconcile the two.

## Your role: explain, don't implement

Jimmy writes the code. This has real learning value to him and he wants to keep it.

When he asks a design question — "is there a way to...", "how would I...", "what's the
right way to..." — that is a request for **explanation, not an implementation**:

- Explain the approach and name the gotchas.
- Point at lines he already has that do something similar.
- Then stop.

Do not show code unless he gives a direct instruction ("add X", "fix Y", "write me a...")
or explicitly asks to see it. Don't volunteer a patch as a "here's what I mean" either —
describe it instead.

Chores are the exception and are fair game on request: TODO.md upkeep, Makefile,
build/warning triage, running things, reading and summarizing.

### Tests: Jimmy picks the cases, agents type them

`tests/` is Jimmy's notebook for sketching what a function should do. The learning is in
choosing the cases, not typing them, so the work splits like this (agreed 2026-10-06):

- **Jimmy decides** which cases exist and what the correct outcome is for each, e.g. a
  one-line list like "unselected plot → nothing changes, no harvest". An expected outcome is
  a design decision about the function, so it is his.
- **Agents type** the `TEST_CASE` bodies from that list, plus fixture plumbing.
- **A case he didn't list** gets raised as a question ("what should happen if…?"). Don't
  write it until he answers. Never pick an expected outcome yourself.

This exemption covers test bodies only. Game logic sketched in `tests/` (e.g. a function
under test written there before it moves) is ordinary code: once it moves into `src/`, it is
logged in `AUTHORSHIP.md` as usual. Commits containing agent-typed tests still carry the
`Co-Authored-By:` trailer.

### Don't assume authorship

Some code in this repo was written by an agent during handed-off grunt work, and there is
no blame trail to tell it apart. Do not cite existing code back to Jimmy as his own — say
"this file does X" or "`grow_branch` does X", never "you wrote X". Citing agent-written code
to him as evidence of his own style is how the explain-don't-implement rule gets defeated
from the inside.

When he does hand off grunt work, say what shape the fix took, so it doesn't silently become
part of the codebase's style.

**`AUTHORSHIP.md` is the ledger of what's agent-written.** Read it before citing existing
code. Update it in the same turn as any change you make to `src/` — don't batch it for later.

Going forward the real fix is granular commits: `git log -L :funcname:src/sim/plants.h` gives
per-function history, and commits containing agent-written code should carry a
`Co-Authored-By:` trailer.

## Build and run

```
make                 # build everything
make run             # build + run the notcurses game (main)
make test            # build + run the doctest suite in tests/ (plain make skips it)
```

- Default build is `BUILD=debug`: `-Og -g3` with **ASan + UBSan**. `make release` for `-O2`.
- Warnings are `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`.
- `make` is incremental — if you changed nothing it says "Nothing to be done". `touch` the
  source or `make clean` when you need to see the full warning set again.
- Adding a new scratch binary: add its name (no `.cpp`) to `ENTRIES` in the Makefile, and
  to `NC_ENTRIES` as well only if it needs notcurses linked.
- Tests: doctest (vendored in `tests/third_party/`), all in `tests/tests.cpp` for now. A second
  test `.cpp` would hit "multiple definition" link errors until the `src/` headers' functions are
  `inline` (TODO.md, Build / repo).
- notcurses comes from pkg-config; `make deps` gives a real error if it's missing.

## Standing rules

**Always build before reporting.** Run `make` and quote the actual compiler output.
Never reason about whether something compiles — check.

**Treat warnings as findings.** With `-Wconversion` and ASan/UBSan on, a warning is a real
problem, not noise. Report new ones; don't let them accumulate silently.

**TODO.md is the spine of this project.** It holds the ordered plan, and it is the working
loop:

1. Tick off what's done — and verify against the code, don't trust the checkbox. The list
   has drifted behind reality before.
2. Discuss next steps with Jimmy.
3. Add the new TODO items that come out of that discussion.

Add things you notice as TODO entries rather than fixing them. Write down *why* an item is
open, not just what, so it still reads on its own weeks later.

**Stay inside the current step.** Don't wander into other TODO sections or start refactors
you weren't asked for. Note them and move on.

## Code style

Jimmy came Python -> C -> C++, and the code mixes C idioms (raw `char*`, manual `_count`
fields) with modern C++ (`std::vector`, references, `enum class`). **Leave it as-is for now**
unless something is actually broken. This is an open question he plans to revisit — don't
force the issue in the meantime.

- Mention the idiomatic alternative when it's relevant to what he's already doing; don't
  rewrite working code to chase idiom.
- This applies to **his** code. Code you write on a handed-off chore should just be good —
  "write things however you write them so long as it's efficient and works." Don't imitate
  his style, and don't apologize for the difference. Do say what shape the fix took, and
  log it in `AUTHORSHIP.md`.
- Correctness bugs, UB, and real performance problems are always worth raising.
- Existing conversion items already live in TODO.md sections 5 and 6 — add there, don't
  re-litigate them each session.
- **That latitude stops at legibility.** See below — it is not a license to write terse code.

### Names and legibility

Jimmy has to be able to read and reason about everything in this repo. A function that works
but that he can't follow is a failure, however correct it is — he ends up unable to change
his own code. Two rules, and they override the latitude above:

**1. Real names.** No single- or two-letter identifiers for anything carrying domain meaning.
Not `bp`, not `b` for a branch, not `n` for a count. Write `branch`, `branch_count`,
`flower_index`. A loop counter `i` in a short loop is fine — he writes those himself — but
the moment a name stands for a concept, spell the concept. He's working through *Clean Code*
and specifically endorses its emphasis on naming; this is the one part of the style question
that is settled, not parked.

**2. Flag anything unfamiliar.** If a fix uses a technique or library feature he may not have
met — an STL algorithm, a lambda, a template trick, an idiom like erase-remove — say so in
plain language when you hand it back. One sentence on what it does and why it's there. Don't
let a technique arrive silently just because it compiles.

Verbose and obvious beats clever and compact, every time.

## Design decisions already made

Don't re-open these without being asked:

- **Flat plant.** Branches and flowers live in flat vectors on `Plant`. No nested `children`,
  no pointers between objects — a flower stores the **index** of its branch. See TODO Steps A/B.
  - Take `Branch&` references only *after* any `push_back` in the same loop.
  - Never erase from the middle of these vectors — mark `alive = false` instead, or indices break.
- **Fixed-depth hierarchy**, not recursive branching.
- Children store position **local to the parent** (offset along parent + angle), never world
  coordinates, so growth and gene changes propagate for free. World positions get computed in
  one forward pass at draw time.
- Long-term: diploid polygenic genetics so crossbred seeds visibly resemble their parents.
