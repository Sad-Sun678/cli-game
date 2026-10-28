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
| `static_cast<size_t>` casts in `branch_roll_pass` (was `branch_roll`), `grow_branch` | Mixed | **Adopted.** Idiom introduced by agent; Jimmy saw it and followed suit. (The `grow_flower` gap noted here previously is closed — its loops use `size_t` now, fixed by Jimmy 2026-09-17.) |
| `grow_flower`, `flower_roll`, `add_flower` (formerly `bud_roll` / `init_bud`) | **Jimmy** | Written and refactored by him. Listed only to correct a bad guess — see below. Renamed 2026-09-17 by the mechanical `bud` -> `flower` pass; authorship of the bodies is unchanged. |
| `generate_rand_float` call sites in `grow_branch` | Agent, handed-off chore | Mechanical substitution only, 2026-09-17. Jimmy asked for the `rand_float(gen, ...)` calls to be swapped to `generate_rand_float({...})`, braced float literals to keep int->float narrowing out of the init. Only argument lists changed. (The `grow_plant` call sites this originally also covered are gone — Jimmy rewrote `grow_plant` entirely, see below.) |
| `grow_plant` + stage functions (`grow_all_branches`, `grow_seedling_stage`, `grow_preflower_stage`, `enforce_plant_growth_cap`) | **Jimmy** | Refactored by him 2026-09-17: the inline lifecycle if-chain became a `switch` dispatching to one-per-stage functions, the duplicated branch loop pulled into `grow_all_branches`, the growth-cap guard named, and the dead `gen` param dropped. Agent explained the approach (break/exhaustive-switch, extract-shared-loop-first); Jimmy wrote all of it. Listed so a future audit doesn't misattribute the new symbols. |
| `bud` -> `flower` rename (fields, `add_flower`, `flower_roll`, `flower_chance`, `flower_growth_rate`) | Agent, handed-off chore | Mechanical rename only, 2026-09-17, at Jimmy's direction. Terminology change he decided on: `Flower` is gender-agnostic, `bud` is the female-specific case. Lifecycle stage names (`preflower`, `flowering`, `FLOWER_START`) deliberately untouched - different concept. No logic changed. |
| `static_cast<int>(i)` in `grow_all_branches`'s call to `grow_branch` | Agent, handed-off chore | 2026-09-22, at Jimmy's request. One cast only: loop counter stays `size_t`, converted to `int` where it's passed as the branch index (index is `int` to match `parent_index`, which needs `-1`). Clears the line-283 `-Wconversion` warning. |
| `max_child_branches` check in `roll_and_spawn_children` | Agent, handed-off chore | 2026-09-22, at Jimmy's request. Removed a leftover `static_cast<size_t>` — both sides are `int` now that `child_count` replaced `children.size()`. Clears the line-207 `-Wsign-compare` warning. |
| everything else in the file | **Jimmy** | Including the Step 4 pointer-to-reference conversion. |

### Retired heuristic — do not reuse

An earlier audit guessed authorship from the trailing `};` after function bodies (a C habit
of Jimmy's, present on `rand_float`, `rand_int`, `sew_seed`, `branch_roll`, `init_branch`,
`grow_plant`, `main`). **It was wrong.** `grow_flower`, `bud_roll` and `init_bud` lack the
semicolon and are entirely Jimmy's. Formatting tells don't survive refactors. Ask him.

## src/main.cpp

Jimmy cleared the old TUI shell 2026-09-22. Current file:

| Symbol | Author | Status |
|---|---|---|
| `main` boilerplate (notcurses init, mouse enable, blocking input loop, `q` to quit, click-position echo) | Agent, at Jimmy's request | 2026-09-22. Starting scaffold for his clickable menu panels; the click echo is a placeholder to show mouse input works. |
| Warning fixes in `init_ncplane_options` and `init_dialog_box_obj` | Agent, handed-off chore | 2026-09-23, at Jimmy's request. Casts and initializers only, no logic changed: `static_cast<unsigned>` on `.rows`/`.cols` (notcurses wants `unsigned`); explicit `.margin_b = 0, .margin_r = 0` so every field of `ncplane_options` is named; `static_cast<int>(text.length()) + 4` in `dialog.size`, the one place the string length turns into an `int`. Everything else in the dialog/struct code is Jimmy's. |
| Position rename in `main.cpp` | Agent, handed-off chore | 2026-09-23, at Jimmy's request. Mechanical rename only, no logic changed: `AbsolutePosition` -> `CellPosition` (Jimmy chose the name); `uiInteractable::abs_position` -> `position_in_dialog`; `DialogBox::position` -> `position_on_screen`; `translate_abs`'s parameter `abs` -> `position`. Names now say what each position is measured from. |
| Parsing fixes in `init_text_storage` (`screen|key=value` format) | Agent, handed-off chore | 2026-10-01, at Jimmy's request. Three fixes to his parser, structure unchanged: `prompt_key` now starts one past the `|` with length `second_delim_pos - prompt_key_start` (was passing an end position as `substr`'s length); `prompt_value` uses `+ 1` (was `+ 2`, ate the first character); insert is `nested_text_map[screen_key][prompt_key] = prompt_value` (was `emplace`, which dropped every line after the first per screen). |
| Dialog-building loop in `init_dialog_manager` | Agent, handed-off chore | 2026-10-01, at Jimmy's request. Adapted to the nested maps: walks `nested_text_map` screen by screen, then prompt by prompt, and stores each box at `dialog_box[screen_key][dialog_box.key]`. The per-prompt body (hardcoded `{10, 0}` position, `init_dialog_box_obj` call) is unchanged. The file-loading loop above it is untouched. |
| Nested `dialog_box` call-site fixes (`ClickedPlane`, `get_clicked_plane`, `build_click_intent`, `main`) | Agent, handed-off chore | 2026-10-01, at Jimmy's request, after he made `DialogManager::dialog_box` a screen -> dialog nested map. `ClickedPlane::key` replaced by `DialogKeys dialog_keys` (struct moved above it so it can be a member); `get_clicked_plane` stores the keys it was given, and (follow-up, same day) only counts a hit when the dialog is `open` — restores the check the pre-nesting version had; `build_click_intent` does the two-level `find` and sets `ClickIntent::key` to the dialog's own key. In `main`: the `init_dialog_panel` loop walks both levels, and the planting-button and `.open` lookups gained a `"garden"` level. No logic changed. |
| `UiManager` / `PlaneManager` removal | Agent, handed-off chore | 2026-10-01, at Jimmy's request — his decision that dialogs already hold everything the plane map duplicated. Both structs deleted. `get_overlapping_clicked_planes` and `detect_ui_click_intention` now take `DialogManager &` directly; `detect_ui_click_intention` lost its unused `top_plane` parameter. Dead locals removed from `main`: `panel_open`, `dialog_panel`, `garden_prompt_keys`, plus the three TODO lines about building the plane/UI managers. |
| Screen keys `std::string` -> `GameScreens` (`screen_from_name`, `DialogKeys::parent_screen`, `GardenScreen::key`, outer keys of `TextStorage::nested_text_map` / `DialogManager::dialog_box`, loop pair types in `handle_dialog_draws` / `get_overlapping_clicked_planes`, `"garden"` lookups in `main`) | Agent, handed-off chore | 2026-10-02, at Jimmy's request. `screen_from_name` is new: maps the file's screen text to the enum in `init_text_storage`, throws `std::runtime_error` on an unknown name (caught by the existing handler in `init_dialog_manager`). Everything else is a type swap; no logic changed. Prompt/dialog keys stay strings. |
| `pending_plot` read in `handle_plot_button_click` | Agent, handed-off chore | 2026-10-03, at Jimmy's request. Removed the handler's own `clicked_pos_copy` + `translate_abs` call; it now takes a `CellPosition &pending_plot` reference to `garden_screen.pending_plot` (already panel-local, set by `build_click_intent` from the hit-test) and uses it for select, occupancy check, `get_plot_at` and deselect. One comment added. Rest of the function's logic unchanged. |
| 3D -> 2D garden indexing in `fill_garden_with_plots` (was `init_garden` until 2026-10-01), `init_garden_panel`, `handle_planting_interaction` | Agent, handed-off chore | 2026-09-24, at Jimmy's request. Jimmy changed `Garden::plots` to 2D and `Plot::pot` to a by-value `Pot`; agent updated the call sites to match. Mechanical: `fill_garden_with_plots`'s row fill is `std::vector<Plot>(cols)` and the per-cell `resize(1)` is gone; the `k` level loop in `init_garden_panel` removed (body unchanged, dedented); `[0]` dropped everywhere. No logic changed. |

### `PositionManager` removal, 2026-10-13

Agent, handed-off chore, at Jimmy's request: his decision to drop the registry (reasoning in
TODO.md). **Deletion only, no new logic.** Removed from `ui_types.h`: `PositionManager`,
`PanelPositionData`, `UiPanel`, `PanelName`. Removed from `ui_manager.h`:
`init_empty_position_manager`, `register_panel_to_position_manager`,
`panel_passes_lookup_with_data`, `get_rect_from_position_manager`, `build_panel_pos_data`,
`push_panel_data_to_init_vector`, `assign_garden_data_to_ui_manager`,
`register_all_panel_positions`, the `UiManager::position_manager` member, their call sites in
`init_ui_manager` / `init_garden_screen_for_ui_manager`, and two commented-out registration
lines in `init_garden`. Everything that remains is unchanged.

### Header split, 2026-10-05

Agent, handed-off chore, at Jimmy's request. **Mechanical move only**: every struct and function
was cut from `main.cpp` and pasted unchanged into a header (checked line-for-line against the
original afterwards). Authorship of every moved body is unchanged, and the entries above still
apply; the symbols just live in other files now:

- `ui_types.h`: `GameScreens`, `InteractionType`, `Prompt`, `string_to_prompt`, `CellPosition`,
  `UiInteractable`, `Size`, `init_ncplane_options`, `translate_abs`
- `garden.h`: `Plot`, `GardenRect`, `Garden`, `GardenScreen`, and the garden-only functions
  (`fill_garden_with_plots`, `draw_garden_panel`, `get_plot_at`, `init_garden_panel`, `grow_garden_plants`, ...)
- `dialog.h`: `DialogBox`, `TextStorage`, `DialogManager`, and the dialog functions
  (`init_text_storage`, `init_dialog_manager`, `register_dialog_boxes`, ...)
- `ui_manager.h`: `UiManager`, `init_garden`, `handle_plot_button_click` and its prompt helpers,
  `handle_planting_dialog_choice_yes/no`
- `click_input.h`: `InteractionKeys` and friends, `ClickedPlane`, `ClickIntent`, `get_clicked_plane`
  through `handle_intended_click`, `handle_input_timout`
- `button_bindings.h`: `Manager`, `DialogComponents`, `GardenPlotComponents`, `ButtonBinding`, and
  everything from `register_lambda_to_button` to `build_bindings`

The new files' agent-written parts are the `#pragma once` lines and the `#include` lists. In
`main.cpp`, the agent replaced the includes the moved code no longer needs with the six new
ones. In `plants.h`, the agent added `#pragma once` at the top. It had no include guard, and
`garden.h` and `player.h` both include it now.

2026-10-05, at Jimmy's request: agent deleted four functions that nothing called —
`put_to_ui_manager` (`ui_manager.h`), `garden_button_pos_at_default` (`button_bindings.h`),
`deselect_all_plots` (`garden.h`) and `generate_rand_int` (`plants.h`). Whole-function
deletions only; nothing else touched.

2026-10-05, at Jimmy's request: in `dialog.h`, agent changed `parse_file_into_text_parts` to
return a `std::vector<TextParts>`. The structure, the delimiter check and both error messages
are Jimmy's. Agent-written: the loop `push_back`s every valid line instead of returning the
first one; the "no text found" throw now fires when the vector is empty after the loop; and
`init_text_storage` loops over the vector to fill `nested_text_map` (the insert line inside
that loop is unchanged). This restores loading every line in the file, which the refactor in
`ffe3c9b` had cut down to the first line only.

2026-10-05, at Jimmy's request: in `garden.h`, agent rewrote `resolve_plant_icons` as
`draw_plant_icons` plus a new helper `icon_for_lifecycle`. The helper's `switch` returns the
letter for each `Lifecycle` stage (same letters as before), with `"?"` after the switch
instead of a `default:` case. `draw_plant_icons` keeps the same nested loop, renames
`_y`/`_x` to `row`/`col`, picks `"."` for an empty plot or the helper's letter for an
occupied one, and makes a single `ncplane_putstr_yx` call per cell. The call in
`draw_garden_panel` was updated to the new name. What gets drawn is unchanged.

2026-10-05, at Jimmy's request: agent moved `Rect` (Jimmy's rename of `GardenRect`) from
`garden.h` to `ui_types.h`, just below `Size`, so `dialog.h` can use it too. Mechanical move;
the struct is unchanged.

### GameManager, 2026-10-07

Agent, handed-off chore, at Jimmy's request (his idea: bundle `UiManager` + `Player` so the
harvest button can reach the player without 4-parameter signatures).

- `game_manager.h` is new: the `GameManager` struct (`ui_manager`, `player`) plus a comment
  that it must never be copied or reassigned, since button lambdas hold references into it.
- `GameManager &` is passed **only** down the button-binding path: `build_bindings`,
  `assign_dialog_box_button_action`, `assign_harvest_prompt_function`. Each one pulls out the
  parts it needs at the top. `assign_harvest_prompt_function` dropped its `GardenScreen &` and
  `Player &` parameters (and Jimmy's TODO about the 4-param signature); its body is unchanged.
  The unfinished harvest call in `assign_dialog_box_button_action` was completed.
- Everything else still takes `UiManager &`, on purpose, so each signature keeps saying what it touches.
- `main`: `GameManager game_manager` built at the top with the player filled in at creation
  (`Player::name` is `const`, so it can't be assigned later), then `ui_manager` and `player`
  are references into it, so the rest of `main` is unchanged. `build_bindings` gets `game_manager`.
- `ui_manager.h` now includes `player.h` (the harvest handlers use `Player`; it only worked
  before because `main.cpp` happened to include `player.h` first).
- `player.h`: `update_player_weed_amount_counter` moved above `put_harvest_in_player_inventory`,
  which calls it. Order change only; it was a compile error.
- Warning cleanup, at Jimmy's request: removed the unused `dialog_components` local in
  `register_button_binding`, and the unused `player` parameter from `init_player_stat_panel`
  (`main.cpp`) plus its call site. Deletions only.

### if-chains -> switches, 2026-10-16

Agent, handed-off chore, at Jimmy's request. Mechanical conversion, no logic changed:
`get_clicked_plane` and `build_click_intent` (`click_input.h`) now `switch` on
`InteractionType`, and `build_interactable_for_nav_option` (`ui_manager.h`) on `NavId`.
Each existing branch became a `case` with its body unchanged; `build_click_intent` gained an
empty `none` case, and the old `else` in `build_interactable_for_nav_option` became the
`NavId::none` case (its commented-out `on_click` line dropped). Point: with `-Wall`, adding an
enum value now warns at every one of these instead of the click silently doing nothing. See
`docs/click_pipeline.md`.

### Click pipeline rename, 2026-10-17

Agent, handed-off chore, at Jimmy's request. Mechanical rename only, no logic changed; Jimmy
chose the names. In `click_input.h` (plus one call in `main.cpp` and the diagram in
`docs/click_pipeline.md`): `ClickedPlane` -> `HitTestResult`, `get_clicked_plane` ->
`hit_test_plane`, `make_clicked_plane` -> `find_clicked_cell`, `resolve_dialog_clicked_plane`
-> `find_clicked_dialog_button`, `push_{dialog,garden}_interaction_on_hit` /
`push_nav_action_on_hit` -> `push_{dialog,garden,nav}_hits`, `build_interaction_values` ->
`build_dialog_interaction_values`, `get_overlapping_clicked_planes` -> `collect_hits`,
`get_topmost_clicked_plane` -> `pick_topmost_hit`, `handle_input_timout` ->
`handle_input_timeout`. Locals followed: `clicked_planes` -> `hits`, `top_clicked` ->
`topmost_hit`, `clicked_plane` -> `hit_result`, and `cp` -> `candidate` in `pick_topmost_hit`.

### Nav cluster layout, 2026-10-17

Agent, at Jimmy's request, after a design discussion where he chose the approach and the
fill order (columns of 4, top to bottom, then the next column to the right). In
`ui_manager.h`: new `NavClusterLayout` struct (start position, button size,
`buttons_per_column`, `column_gap`, all with default member initializers), held as
`NavCluster::layout`. `position_nav_cluster_option` rewritten: takes the button index and
the layout, returns a `Rect`, and works out row/column from the index with `%` and `/`
instead of taking mutable offsets by reference. In `init_nav_cluster_for_ui_manager` only the
`x_offset`/`y_offset` locals and the `y_offset += 1` line went; the rest of the loop is
unchanged. `column_gap = 1` was the agent's pick — Jimmy didn't specify spacing.

### BackgroundColor enum, 2026-10-17

Agent, at Jimmy's request. In `ui_types.h`: `enum class BackgroundColor : uint64_t`, each
value an `NCCHANNELS_INITIALIZER` with white foreground. Jimmy chose the names (lowercase) and
green / purple / orange / blue / red. `green` (0,100,0) and `purple` (217,0,255) are the values
already used in the code. The agent picked the RGB for orange/blue/red and added yellow, cyan,
gray and black. Same day, at Jimmy's request, the five call sites were swapped to
`static_cast<uint64_t>(BackgroundColor::...)` (his choice of the cast over a plain enum):
`panel_color` in `draw_player_stat_panel` (`main.cpp`), `draw_dialog_panel` (`dialog.h`) and
`draw_garden_panel` (`garden.h`); the `ncplane_set_base` call in `wipe_plane`; and
`background_color` in `init_nav_cluster_for_ui_manager`. Only the initializers changed —
variable names and types left as they were.

### Random background color, 2026-10-17

Agent, at Jimmy's request; he specified count-then-roll. In `ui_types.h`:
`ALL_BACKGROUND_COLORS` (`constexpr std::array` listing every `BackgroundColor`, because the
enum's values are channel pairs, not 0..N, and C++ can't loop over an enum) and
`count_background_colors` (returns its size). In `ui_manager.h`:
`pick_random_background_color` calls `count_background_colors` itself, rolls an index with
`generate_rand_int`, and returns the color cast to `uint64_t`. Jimmy confirmed the count is
called inside (no parameter). At his request black is excluded from picks: the function
rerolls in a `while` loop until the color isn't `BackgroundColor::black` (the reroll was the
agent's choice of how; black stays in `ALL_BACKGROUND_COLORS`). Wired in: the nav loop in
`init_nav_cluster_for_ui_manager` sets `background_color = pick_random_background_color()`.

### Nav button width and label centering, 2026-10-17

Agent, at Jimmy's request, from a plan he approved; he set the rule (width = longest label
+ 2), asked for the longest-label search as its own function, and chose centering at draw
time. In `ui_manager.h`: `find_longest_nav_label_length` (loops the `NavId`s through
`return_string_from_enum_index`, plain `if` for the max) and `decide_nav_button_width`
(longest + `padding_per_side * 2`). `init_nav_cluster_for_ui_manager` gained one line before
its loop writing that width into `layout.button_size.cols`; a comment on `NavClusterLayout`'s
`cols = 6` notes it's overwritten. In `ui_types.h`: `calculate_centered_x(container_width,
text_length)`. In `main.cpp`'s `draw_nav_cluster`: the label's hardcoded x of `1` replaced by
a `label_x` local from `calculate_centered_x`.

### Click pipeline teardown, 2026-10-27

Agent, handed-off chore, at Jimmy's request: clearing the old pipeline before he writes its
replacement (plan in TODO.md, "Click pipeline rewrite"). **Deletion only, no new logic.**
`click_input.h` is down to its includes and `handle_input_timeout` (unchanged). Removed from
it: the `*InteractionValues` structs, `InteractionKeys`, `HitTestResult`, `ClickIntent`, and
every function from `get_dialog_plane` to `handle_intended_click`, along with Jimmy's
uncommitted shop additions to them. Removed from `ui_types.h`: `InteractionType`. In
`main.cpp`: the `detect_ui_click_intention` / `handle_intended_click` call replaced by a
one-line TODO comment. The click pipeline rename entry above now describes code that no
longer exists.

### New click pipeline + `Rect` hitbox, 2026-10-27

Agent, at Jimmy's request ("just fix it"), after he asked which design fit his objects and
the agent recommended one entry per button. **New logic, all agent-written, not yet
reviewed by Jimmy.**

- `click_input.h`: `ClickTarget` (a plane + a pointer to the `UiInteractable` on it),
  `add_{nav,dialog,garden,shop}_click_targets`, `gather_click_targets` (nav and open
  dialogs on every screen, then the open screen's own targets), `is_click_on_plane`,
  `is_target_plane`, `find_topmost_clicked_plane` (walks the pile top-down; the first
  target plane under the click wins, so a plane blocks the ones beneath it),
  `find_clicked_button` (enabled button whose hitbox holds the plane-local click), and
  `handle_click`, called from `main.cpp` where the old pipeline was.
- `ui_types.h`: `UiInteractable::position_in_panel` replaced by `Rect hitbox` (the TODO
  item "After the shop: `UiInteractable` hitbox"). `Rect`/`Size` moved above it, and
  `rect_contains` added.
- Hitbox call sites: `init_dialog_buttons` and `draw_dialog_panel` (dialog.h),
  `init_sell_option_interactable` (shop_screen.h, the whole plane), `build_nav_option`
  (ui_manager.h, the whole plane; the `{-1,-1}` placeholder line in
  `build_interactable_for_nav_option` went), and the `tests/tests.cpp` fixture.
- `build_plot_interactables`: each plot's `on_click` lambda is built inside the loop and
  captures its own `plot_position` by value. `handle_plot_button_click` gained a
  `CellPosition clicked_plot` parameter and sets `pending_plot` from it (only when no plot
  is selected, same as the old `build_garden_panel_click_intent`). The stale comment there
  went.
- `get_clicked_dialog_button_index` (dialog.h) deleted. Nothing called it any more.

### Sell button actions assigned after build, 2026-10-27

Agent, handed-off chore, at Jimmy's request (his design: pull the `on_click` assignment out
of init and run it once everything is built). In `shop_screen.h`: `decide_sell_option_action`
gained a `SellCounter &counter` parameter (the switch body is unchanged; Jimmy wires it).
The `on_click` line left `init_sell_option_interactable`. New `assign_sell_option_actions`
loops `button_cluster` and sets each `on_click`, called at the end of `init_shop_screen` once
the cluster sits in `UiManager`.

### Player and economy wired into sell actions, 2026-10-27

Agent, direct request. `decide_sell_option_action` gained `Player &player` and
`Economy &economy` parameters; the sell case's lambda now captures
`[&counter, &player, &economy]` with an empty body (Jimmy writes the sell logic).
`shop_screen.h` includes `player.h` and `economy.h`. `assign_sell_option_actions` moved from
`shop_screen.h` to `button_bindings.h` and now takes `GameManager &` (Jimmy's call), pulling
out the sell cluster, player and economy itself; `shop_screen.h` can't see `GameManager`.
Its call moved out of `init_shop_screen` into `main()`, right after `init_ui_manager`.

### Shop inventory display, 2026-10-27

Agent, direct request, built on Jimmy's `InventoryDisplayLayout` / `InventoryOption` /
`InventoryDisplay` structs and his spec (one row per flower in each `Harvest`, label is
`genetics.name + " | tier " + tier + " | " + grams + "g"` with grams = `size * quantity`, odd rows' green lowered by `color_difference`, clicked
row turns `selected_color` and its index goes on `InventoryDisplay`). Added to his structs:
`InventoryOption::button`, `harvest_index`, `flower_index`; `InventoryDisplay::layout`,
`has_selection`, and a `0` default for `selected_option`. New in `shop_screen.h`:
`darken_background_green`, `pick_inventory_row_color`, `build_inventory_label`,
`select_inventory_option`, `build_inventory_options`, `inventory_rows_match`,
`destroy_inventory_planes`, `refresh_inventory_display` (rebuilds the row planes only when
the harvests no longer match the rows, and clears the selection when it does). New in
`main.cpp`: `draw_inventory_display`, called with `refresh_inventory_display` in the shop
case of `run_game_tick`. `add_shop_click_targets` (click_input.h) also adds the rows.

### Weed total counts every flower, 2026-10-27

Agent, direct request. In `update_player_weed_amount_counter` (player.h) the inner loop now
adds `flower.size * quantity` instead of `size` alone, through a `const Flower &flower` local.
Each harvest flower is an average of `quantity` flowers, so `size` alone undercounted.

### sell_weed body, 2026-10-27

Agent, direct request ("finish my sell weed function"). In `economy.h`, `sell_weed` gained
`size_t harvest_index, size_t flower_index` parameters (economy.h can't see `InventoryDisplay`,
so the caller passes the selected row's indices). Body: non-bud or zero-quantity flowers sell
nothing; pays `amount * street_price` minus `oversupply_price_discount` of that into
`player.money`; takes the grams off the flower's average `size` (keeps `quantity`); adds
`amount` to `grams_sold_during_moving_period`; recounts `weed_amount`. Jimmy's guard comment
kept. The sell lambda in `decide_sell_option_action` is still empty (his to wire).

## src/dialog_test.cpp

| Symbol | Author | Status |
|---|---|---|
| File skeleton (header comment, `#include <iostream>`, empty `main`) | Agent, at Jimmy's request | 2026-09-28. Blank scratch binary for Jimmy to prototype the dialog-text loader in before moving it into `main` as a header. Everything he writes into it is his. **Untracked** (in `.gitignore`) since 2026-09-29 at Jimmy's request — local scratch pad only, still built by `make` via `ENTRIES`. |

## Project files

| File | Author | Status |
|---|---|---|
| `TODO.md` | Jimmy's plan, agent-formatted | Content and ordering are his. Agent restructured and re-annotated it 2026-09-15. |
| `AGENTS.md` | Agent, from Jimmy's answers | Written 2026-09-15 to his direction. |
| `AUTHORSHIP.md` | Agent | This file. |
| `Makefile` | Not audited | 2026-09-22 agent edit at Jimmy's request: `plants` removed from `ENTRIES` (plant sim is now shared code, not its own binary); two comments updated to match. 2026-09-28 agent edit at Jimmy's request: `dialog_test` added to `ENTRIES` (not `NC_ENTRIES`). 2026-10-02 agent edit at Jimmy's request: `SRCS`'s `find` now skips `*.old.cpp` (`! -name '*.old.cpp'`), plus a one-line comment, so reference copies like `src/main.old.cpp` aren't linked in as shared code. Same day: `make old` target added (builds `src/main.old.cpp` with notcurses into `build/<BUILD>/main.old` and runs it; not in `ENTRIES`, so plain `make` skips it; its `.d` file added to the `-include` line). 2026-10-04 agent edit at Jimmy's request: the `docs` target's last line now echoes a full `file://` URL built with `$(abspath build/docs/html/index.html)` instead of a relative `$(BUILD_DIR)` path. 2026-10-05 agent edit at Jimmy's request: new `# ---- tests ----` section and `make test` target. Builds every `tests/*.cpp` into `build/<BUILD>/tests/run_tests` with the notcurses flags and `-isystem tests/third_party` (so doctest's own code doesn't trip our warnings), links `COMMON_OBJS`, and runs it. `test` added to `.PHONY`; test `.d` files added to the `-include` line. Plain `make` doesn't build tests. |
| `tests/tests.cpp` | Agent, at Jimmy's request | 2026-10-05. Skeleton only: header comment, `DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN` + doctest include, and includes for every game header. No tests. Every test Jimmy writes into it is his. Exception: the first test case, "parse_dialog_file_line splits a valid line into its three parts", was written by the agent 2026-10-05 at Jimmy's request, as a worked example of what a test looks like. **Standing rule from 2026-10-06:** test bodies may be agent-typed from Jimmy's case list, and they get no per-test entries here. The cases and expected outcomes are always his (see AGENTS.md, "Tests: Jimmy picks the cases, agents type them"). This covers test bodies only. Game logic drafted here gets logged normally once it moves to `src/`. |
| `tests/third_party/doctest/` | Third-party | doctest 2.4.11 (`doctest.h` + `LICENSE.txt`, MIT), downloaded unmodified from the doctest GitHub release tag 2026-10-05. |
| `.vscode/c_cpp_properties.json`, `.vscode/tasks.json` | Not audited | 2026-10-05 agent edit at Jimmy's request: `tests/third_party` added to IntelliSense's `includePath`; a `make test` task added. |
| `.gitignore` | Agent, at Jimmy's direction | Added 2026-09-17. Keeps `TODO.md` (local working notes) out of version control. 2026-09-29: `src/dialog_test.cpp` and its stray binary `src/dialog_test` added, at Jimmy's request. 2026-10-02: `src/*.old.cpp` added, at Jimmy's request — local reference copies of earlier versions (first one: `src/main.old.cpp`, which holds Jimmy's uncommitted 2026-10-02 click-intent refactor of `main.cpp`. He chose to restart `main.cpp` from commit `7eb49a6` and pull pieces of the refactor across by hand; agent swapped the two files at his request. No code changed in the swap). `AGENTS.md` and `AUTHORSHIP.md` are deliberately **tracked** — a `Co-Authored-By: Claude` trailer without this ledger beside it misreads as the whole thing being agent-written. |
