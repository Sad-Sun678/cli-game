# Click pipeline {#click_pipeline}

How a mouse click turns into a button's `on_click`, and every place you have to
touch when you add something new. Click any box in the diagrams to jump to that
function's page (and its doxygen call graph).

**Colors used in both diagrams:**
- **Orange**: the compiler catches it if you forget. Either it's a `switch` (`-Wall`
  warns about the missing case) or later steps won't compile without it.
- **Red**: forgetting it is **silent**: it compiles, and the click just does
  nothing. These are call sites and functions nothing checks for. (If you ever
  add an `if` chain on one of these enums, it's red too. Prefer a `switch`.)
- **Grey**: shared code. Leave it alone.

## Making something new clickable

Clickable so far: nav buttons, open dialogs' buttons, garden plots, seed options, and the
shop's sell buttons, amount buttons and inventory rows. Each one is a `UiInteractable`
paired with the plane it sits on in a `ClickTarget`. Every numbered box is a place to add
code. Follow a click left to right.

\dot
digraph click_pipeline {
    rankdir=LR;
    newrank=true;
    nodesep=0.3;
    node [shape=box, style="rounded,filled", fontname="Helvetica", fontsize=10, fillcolor="#eeeeee"];
    edge [fontname="Helvetica", fontsize=9];

    subgraph cluster_setup {
        label="At init (your component's header)";
        style=dashed;
        button [label="1. UiInteractable on your component\nset hitbox, enabled and on_click\n(on_click defaults to doing nothing)", fillcolor="#ffb3b3", URL="\ref UiInteractable"];
    }

    main_click [label="main loop\nNCKEY_BUTTON1", shape=ellipse, fillcolor="#ffffff"];

    subgraph cluster_gather {
        label="A. Gather everything clickable right now";
        handle    [label="handle_click", URL="\ref handle_click"];
        gather    [label="3. gather_click_targets\ncall your add_* here\n(outside the open_screen switch if it's on every\nscreen, inside it if it belongs to one screen)", fillcolor="#ffb3b3", URL="\ref gather_click_targets"];
        add_targets [label="2. add_*_click_targets\nwrite one: push a ClickTarget\n{plane, &button} per button\n(copy add_nav_click_targets)", fillcolor="#ffb3b3", URL="\ref add_nav_click_targets"];
    }

    subgraph cluster_plane {
        label="B. Find the topmost plane under the click";
        topmost   [label="find_topmost_clicked_plane\n(z-order: top of the pile down)", URL="\ref find_topmost_clicked_plane"];
        is_target [label="is_target_plane", URL="\ref is_target_plane"];
        on_plane  [label="is_click_on_plane", URL="\ref is_click_on_plane"];
    }

    subgraph cluster_button {
        label="C. Find the button on that plane";
        find_button [label="find_clicked_button\nenabled + hitbox contains the click", URL="\ref find_clicked_button"];
        on_click    [label="UiInteractable::on_click()", shape=ellipse, fillcolor="#ffffff"];
    }

    button -> add_targets [style=dashed, label="pointed at by"];
    main_click -> handle -> gather -> add_targets;
    handle -> topmost [label="then, with all targets"];
    topmost -> is_target;
    topmost -> on_plane;
    handle -> find_button [label="top plane"];
    find_button -> on_click;

    { rank=same; main_click; button; }
    { rank=same; gather; topmost; }
    { rank=same; add_targets; is_target; on_plane; find_button; }
}
\enddot

A new screen means a new `GameScreens` value, and the `switch` in `gather_click_targets`
warns until it has a case for it (orange).

## Adding a button of a kind that already exists (a new nav option)

The common case. Four places, all keyed on `NavId`. `init_nav_cluster_for_ui_manager`
loops over every `NavId` before `none`, so it picks the new one up by itself, and
the click pipeline above needs no changes.

\dot
digraph nav_option {
    rankdir=LR;
    node [shape=box, style="rounded,filled", fontname="Helvetica", fontsize=10, fillcolor="#eeeeee"];
    edge [fontname="Helvetica", fontsize=9];

    nav_id   [label="1. NavId\nadd the value BEFORE none\n(the loop stops at none)", fillcolor="#ffd59a", URL="\ref NavId"];
    label_fn [label="2. return_string_from_enum_index\nthe label (and plane name)", fillcolor="#ffd59a", URL="\ref return_string_from_enum_index"];
    enabled_fn [label="3. build_interactable_for_nav_option\nenabled or not", fillcolor="#ffd59a", URL="\ref build_interactable_for_nav_option"];
    lambda_fn [label="4. determine_nav_option_lambda\nwhat the click does\n(plus an open_*_screen helper)", fillcolor="#ffd59a", URL="\ref determine_nav_option_lambda"];

    init_loop [label="init_nav_cluster_for_ui_manager\none plane per NavId,\none row down each", URL="\ref init_nav_cluster_for_ui_manager"];
    nav_map   [label="ui_manager.nav_cluster.nav_planes\n(NavId -> NavOption)", shape=cylinder, fillcolor="#ffffff"];

    nav_id -> init_loop [label="loop over"];
    label_fn -> init_loop;
    enabled_fn -> init_loop;
    lambda_fn -> init_loop;
    init_loop -> nav_map;
}
\enddot
