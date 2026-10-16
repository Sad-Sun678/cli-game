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

## Adding a new clickable kind (a new `InteractionType`)

Rare. Garden, dialog and nav are the three kinds so far. Every numbered box is a
place to add code. Follow a click left to right.

\dot
digraph click_pipeline {
    rankdir=LR;
    newrank=true;
    nodesep=0.3;
    node [shape=box, style="rounded,filled", fontname="Helvetica", fontsize=10, fillcolor="#eeeeee"];
    edge [fontname="Helvetica", fontsize=9];

    subgraph cluster_types {
        label="Types (click_input.h / ui_types.h)";
        style=dashed;
        interaction_type [label="1. InteractionType\nadd the enum value", fillcolor="#ffd59a", URL="\ref InteractionType"];
        values_struct    [label="2. new *InteractionValues struct\n(what identifies which one was clicked)", fillcolor="#ffd59a"];
        keys_field       [label="3. InteractionKeys\nadd a field of that struct", fillcolor="#ffd59a", URL="\ref InteractionKeys"];
        interaction_type -> values_struct -> keys_field [style=invis];
    }

    main_click [label="main loop\nNCKEY_BUTTON1", shape=ellipse, fillcolor="#ffffff"];

    subgraph cluster_find {
        label="A. Find every plane under the click";
        detect      [label="detect_ui_click_intention", URL="\ref detect_ui_click_intention"];
        overlapping [label="5. get_overlapping_clicked_planes\ncall your push_* here\n(outside the open_screen switch if it's on every\nscreen, inside it if it belongs to one screen)", fillcolor="#ffb3b3", URL="\ref get_overlapping_clicked_planes"];
        push_on_hit [label="6. push_*_on_hit\nwrite one: loop over candidates,\nbuild keys, push if hit", fillcolor="#ffb3b3", URL="\ref push_nav_action_on_hit"];
        build_keys  [label="4. build_*_interaction_keys\n(copy build_nav_interaction_keys)", fillcolor="#ffd59a", URL="\ref build_nav_interaction_keys"];
    }

    subgraph cluster_hit {
        label="B. Hit-test one candidate";
        get_clicked    [label="7. get_clicked_plane\nadd a branch", fillcolor="#ffd59a", URL="\ref get_clicked_plane"];
        make_clicked   [label="make_clicked_plane\n(or resolve_dialog_clicked_plane\nfor per-button hit-testing)", URL="\ref make_clicked_plane"];
        get_plane_node [label="8. get_plane\nadd a case: return your ncplane*", fillcolor="#ffd59a", URL="\ref get_plane"];
    }

    subgraph cluster_pick {
        label="C. Pick the topmost hit";
        topmost [label="get_topmost_clicked_plane\n(z-order)", URL="\ref get_topmost_clicked_plane"];
    }

    subgraph cluster_act {
        label="D. Turn it into an action";
        build_intent [label="9. build_click_intent\nadd a branch: point target\nat the UiInteractable", fillcolor="#ffd59a", URL="\ref build_click_intent"];
        handle       [label="handle_intended_click\n(called from main)", URL="\ref handle_intended_click"];
        on_click     [label="UiInteractable::on_click()", shape=ellipse, fillcolor="#ffffff"];
    }

    main_click -> detect -> overlapping;
    overlapping -> push_on_hit [label="once per kind"];
    push_on_hit -> build_keys [label="per candidate"];
    build_keys -> get_clicked -> make_clicked -> get_plane_node;

    detect -> topmost [label="then, with all hits"];
    topmost -> build_intent [label="top hit"];
    build_intent -> handle [label="ClickIntent"];
    handle -> on_click;

    { rank=same; main_click; interaction_type; }
    { rank=same; detect; topmost; values_struct; }
    { rank=same; overlapping; build_intent; keys_field; }
    { rank=same; push_on_hit; handle; }
    { rank=same; build_keys; on_click; }
}
\enddot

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
