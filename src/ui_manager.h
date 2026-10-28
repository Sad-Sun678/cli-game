#pragma once

#include <garden.h>
#include <dialog.h>
#include <player.h>
#include <ui_types.h>
#include <shop_screen.h>
#include <notcurses/notcurses.h>

struct NavOption{
    ncplane* plane;
    Rect rect;
    u_int64_t background_color;
    std::string label;
    NavId nav_id;
    UiInteractable button;

};

// Fixed placement settings for the nav buttons. Buttons fill a column top to bottom,
// then the next column starts to the right.
struct NavClusterLayout{
    CellPosition start = {.y = 0, .x = 20};
    Size button_size = {.rows = 1, .cols = 6}; // cols is overwritten at init by decide_nav_button_width
    int buttons_per_column = 3;
    int column_gap = 1; // blank cells between one column of buttons and the next
};

struct NavCluster{
    std::unordered_map<NavId, NavOption> nav_planes;
    NavClusterLayout layout;
};

struct UiManager{
    GardenScreen garden_screen;
    ShopScreen shop_screen;
    DialogManager dialog_manager;
    GameScreens open_screen;
    NavCluster nav_cluster;
    ncplane *main_screen;
    notcurses *terminal;
    CellPosition clicked_pos;
    bool screens_ready;
};

notcurses* init_ncurses(){
    notcurses_options options{};
    options.flags = NCOPTION_SUPPRESS_BANNERS;
    notcurses *terminal = notcurses_init(&options, nullptr);
    return terminal;
}
int handle_ncurses_fail_open(notcurses* terminal){
    if(terminal == nullptr){
        std::fprintf(stderr, "notcurses_init failed\n");
        return EXIT_FAILURE;
    } 
    else {
        return EXIT_SUCCESS;
    }
}
void wipe_plane(ncplane *plane){
    ncplane_erase(plane);
    ncplane_set_base(plane," ", 0 ,static_cast<uint64_t>(BackgroundColor::black) );
};
void set_plot_at_selected_true(UiManager &ui_manager, CellPosition &cell_position){
    get_plot_at(ui_manager.garden_screen.garden, cell_position).selected = true;
}

void handle_harvest_prompt_display(UiManager &ui_manager, Plot &selected_plot){
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    GardenScreen &garden_screen = ui_manager.garden_screen; 

    if(selected_plot.pot.plant.lifecycle == Lifecycle::harvest) {
        dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::harvest_prompt).open = true;
    } else {
        deselect_plot(garden_screen.garden, garden_screen.pending_plot);
    }

}
std::string return_string_from_enum_index(int enum_index){
    //Todo replace hacked in error handling
    switch(static_cast<NavId>(enum_index)){
        case NavId::shop : return "Shop"; break; 
        case NavId::garden : return "Garden"; break;
        case NavId::none : return "Error"; break;
    }
    return "Error";
}

void prompt_harvest_if_ready(UiManager &ui_manager, Plot &selected_plot){
    DialogManager &dialog_manager = ui_manager.dialog_manager; 
    if(selected_plot.occupied && !dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::harvest_prompt).open){
        handle_harvest_prompt_display(ui_manager, selected_plot);
    }
}

void display_planting_prompt_if_dialog_not_open(DialogManager &dialog_manager){
    if (!dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::planting_prompt).open){
        dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::planting_prompt).open = true;
    }
}

void handle_plot_button_click(UiManager &ui_manager, CellPosition clicked_plot){
    Garden &garden = ui_manager.garden_screen.garden;
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    CellPosition &pending_plot = ui_manager.garden_screen.pending_plot;

    if ( !check_if_any_plots_selected(garden)){
        pending_plot = clicked_plot;
        Plot &selected_plot = get_plot_at(garden, pending_plot);
        set_plot_at_selected_true(ui_manager,pending_plot);
        if(selected_plot.occupied){
            if(is_plot_harvestable(ui_manager.garden_screen.garden.plots[pending_plot.y][pending_plot.x])){
                prompt_harvest_if_ready(ui_manager, selected_plot);
            }
            if(is_plot_harvested(garden.plots[pending_plot.y][pending_plot.x])){
                // TODO:
                //more logic needs to be added reguarding the fact that a pot is left behind and a replant inits a debug pot. should keep old pot.
                //check could potentially be rigged here or in the actual planting function itself checking if plot.pot = whatever I decide means its still there type check
                display_planting_prompt_if_dialog_not_open(dialog_manager);
            }
        } else {
            display_planting_prompt_if_dialog_not_open(dialog_manager);
        }
    }
}
std::vector<UiInteractable> build_plot_interactables(UiManager &ui_manager){
    std::vector<UiInteractable> plot_button_vector;
    UiInteractable plot_button;

    plot_button.enabled = true;

    Garden &garden = ui_manager.garden_screen.garden;

    for(size_t i = 0; i < garden.plots.size(); i++){

        for(size_t j = 0; j < garden.plots[i].size(); j++){

            CellPosition plot_position = {static_cast<int>(i),static_cast<int>(j)};
            plot_button.hitbox = {plot_position, {1, 1}};
            // plot_position is copied into the lambda, so each plot's button remembers its own cell
            plot_button.on_click = [&ui_manager, plot_position](){handle_plot_button_click(ui_manager, plot_position);};
            plot_button_vector.push_back(plot_button);

        }
    }

    return plot_button_vector;
}

void init_garden_interactables(UiManager &ui_manager){
    Garden &garden = ui_manager.garden_screen.garden;

    std::vector<UiInteractable> interactables = build_plot_interactables(ui_manager);

    int vec_idx = 0;

    for(size_t i = 0; i < garden.plots.size(); i++){
        for(size_t j = 0; j < garden.plots[i].size(); j++){
            garden.plots[i][j].plot_button = interactables[vec_idx];
            vec_idx ++;
        }
    }
}
Garden init_garden(ncplane *screen, Rect &garden_rect){
    Garden garden;
    Size &garden_size = garden_rect.size;
    garden.garden_rect = garden_rect;
    fill_garden_with_plots(garden_size.rows, garden_size.cols,garden);
    
    init_garden_panel(screen,garden);
    // ui_manager.garden_screen.garden = garden;
    // init_garden_interactables(ui_manager);
    return garden;
}

void handle_harvest_dialog_choice_yes(GardenScreen &garden_screen, Player &player, DialogBox &dialog){
    Garden &garden = garden_screen.garden;
    Harvest harvest = harvest_plot(garden.plots[garden_screen.pending_plot.y][garden_screen.pending_plot.x]);
    put_harvest_in_player_inventory(harvest, player);
    deselect_plot(garden, garden_screen.pending_plot);
    hide_dialog_panel(dialog);
}

void handle_harvest_dialog_choice_no(GardenScreen &garden_screen, DialogBox &dialog){
    Garden &garden = garden_screen.garden;
    deselect_plot(garden, garden_screen.pending_plot);
    hide_dialog_panel(dialog);
}

void handle_planting_dialog_choice_yes(Garden &garden, CellPosition &pending_plot, DialogBox &dialog) {
    garden.plots[pending_plot.y][pending_plot.x].occupied = true;
    Pot debug_pot = init_debug_pot();
    garden.plots[pending_plot.y][pending_plot.x].pot = debug_pot;
    deselect_plot(garden, pending_plot);
    hide_dialog_panel(dialog);
}
void handle_planting_dialog_choice_no(Garden &garden, CellPosition &pending_plot, DialogBox &dialog) {
    deselect_plot(garden, pending_plot);
    hide_dialog_panel(dialog);
}
void init_garden_screen_for_ui_manager(UiManager &ui_manager, Rect &garden_rect){
    ui_manager.garden_screen.garden = init_garden(ui_manager.garden_screen.root, garden_rect);
    init_garden_interactables(ui_manager);
    ui_manager.garden_screen.ready = true;
}

void init_dialog_boxes_for_ui_manager(UiManager &ui_manager){
        std::vector<std::string> dialog_filenames = {"src/dialog_text.txt"};
        ui_manager.dialog_manager = init_dialog_manager(dialog_filenames);
        register_dialog_boxes(ui_manager.main_screen,ui_manager.dialog_manager);
};

ncplane* init_nav_option_plane(ncplane *screen, Rect &rect,std::string &button_label){
    
    struct ncplane_options player_plane_opts = init_ncplane_options(rect.position.y, rect.position.x, rect.size.rows, rect.size.cols,button_label.c_str()); // 0, 20 , 1 , 6 first position
    ncplane *player_plane = ncplane_create(screen, &player_plane_opts);
    
    return player_plane;
};

Rect position_nav_cluster_option(int button_index, NavClusterLayout const &layout){
    int column = button_index / layout.buttons_per_column;
    int row = button_index % layout.buttons_per_column;
    int column_width = layout.button_size.cols + layout.column_gap;

    Rect option_rect;
    option_rect.position.y = layout.start.y + row * layout.button_size.rows;
    option_rect.position.x = layout.start.x + column * column_width;
    option_rect.size = layout.button_size;
    return option_rect;
}
uint64_t pick_random_background_color(){
    int color_count = count_background_colors();
    // black is the screen's own color, so reroll until something else comes up
    BackgroundColor color = BackgroundColor::black;
    while(color == BackgroundColor::black){
        int color_index = generate_rand_int({0, color_count - 1});
        color = ALL_BACKGROUND_COLORS[static_cast<size_t>(color_index)];
    }
    return static_cast<uint64_t>(color);
}

int find_longest_nav_label_length(){
    int longest_length = 0;
    for(int i = 0; i < static_cast<int>(NavId::none); i++){
        std::string label = return_string_from_enum_index(i);
        int label_length = static_cast<int>(label.length());
        if(label_length > longest_length){
            longest_length = label_length;
        }
    }
    return longest_length;
}

int decide_nav_button_width(){
    int padding_per_side = 1;
    return find_longest_nav_label_length() + padding_per_side * 2;
}

// A hidden screen root sits this far left of the terminal. It's wider than any real terminal,
// so the root stays fully off-screen even after a resize grows it.
const int HIDDEN_SCREEN_ROOT_X = -10000;

// Makes a transparent plane covering the whole terminal at 0,0, so the planes created on it
// can keep using absolute coordinates. ncplane_resize_maximize is notcurses' built-in resize
// callback: it resizes the root to match the terminal whenever the window changes size.
ncplane* create_screen_root(ncplane *main_screen, const char *name){
    unsigned terminal_rows = 0;
    unsigned terminal_cols = 0;
    ncplane_dim_yx(main_screen, &terminal_rows, &terminal_cols);
    struct ncplane_options root_options = init_ncplane_options(0, 0, static_cast<int>(terminal_rows), static_cast<int>(terminal_cols), name);
    root_options.resizecb = ncplane_resize_maximize;
    ncplane *root = ncplane_create(main_screen, &root_options);

    uint64_t transparent_channels = 0;
    ncchannels_set_fg_alpha(&transparent_channels, NCALPHA_TRANSPARENT);
    ncchannels_set_bg_alpha(&transparent_channels, NCALPHA_TRANSPARENT);
    ncplane_set_base(root, "", 0, transparent_channels);
    return root;
}

// Child planes move with their parent, so moving a root moves the whole screen.
void hide_screen_root(ncplane *root){
    ncplane_move_yx(root, 0, HIDDEN_SCREEN_ROOT_X);
}
void show_screen_root(ncplane *root){
    ncplane_move_yx(root, 0, 0);
}

void open_shop_screen(UiManager *ui_manager){
    hide_screen_root(ui_manager -> garden_screen.root);
    show_screen_root(ui_manager -> shop_screen.root);
    ui_manager -> open_screen = GameScreens::shop;
}
void open_garden_screen(UiManager *ui_manager){
    hide_screen_root(ui_manager -> shop_screen.root);
    show_screen_root(ui_manager -> garden_screen.root);
    ui_manager -> open_screen = GameScreens::garden;
}

UiInteractable build_interactable_for_nav_option(NavId &nav_id){
    UiInteractable nav_button;
    switch(nav_id){
        case(NavId::shop):{
            nav_button.label = "shop"; // dont read this value truth is in the NavId
            nav_button.enabled = true;
            break;
        }
        case(NavId::garden):{
            nav_button.label = "garden";
            nav_button.enabled = true;
            break;
        }
        case(NavId::none):{
            nav_button.label = "none";
            nav_button.enabled = false;
            break;
        }
    }
    return nav_button;
}

NavOption build_nav_option(ncplane *plane, Rect &rect, u_int64_t &background_color, std::string &label, NavId &nav_id){
    NavOption option;
    option.plane = plane;
    option.rect = rect;
    option.background_color = background_color;
    option.label = label;
    option.nav_id = nav_id;
    option.button = build_interactable_for_nav_option(nav_id);
    option.button.hitbox = {{0, 0}, rect.size}; // the button fills its whole plane
    return option;
}

std::function<void()> determine_nav_option_lambda(NavOption &nav_option, UiManager &ui_manager){
    switch(nav_option.nav_id){
        case(NavId::shop):{
            return [&ui_manager](){open_shop_screen(&ui_manager);};
        }
        case(NavId::garden):{
            return [&ui_manager](){open_garden_screen(&ui_manager);};
        }
        case(NavId::none):{
            return [](){};
        }
    }
    return [](){};
};


void init_nav_cluster_for_ui_manager(UiManager &ui_manager){
    std::vector<NavOption> options;
    // every button is as wide as the longest label, so this has to be set before any are built
    ui_manager.nav_cluster.layout.button_size.cols = decide_nav_button_width();

    for(int i = 0; i < static_cast<int>(NavId::none); i++){

        Rect option_rect = position_nav_cluster_option(i, ui_manager.nav_cluster.layout);


        u_int64_t background_color = pick_random_background_color();
        std::string button_label = return_string_from_enum_index(i); 
        ncplane *plane = init_nav_option_plane(ui_manager.main_screen,option_rect, button_label);
        NavId nav_id = static_cast<NavId>(i);

        options.push_back(build_nav_option(plane, option_rect, background_color, button_label, nav_id));
        
        NavId key = options[i].nav_id;
        NavOption &option = options[i];
        options[i].button.on_click = determine_nav_option_lambda(option, ui_manager);
        ui_manager.nav_cluster.nav_planes[key] = option;
    }
}
void init_shop_screen_for_ui_manager(UiManager &ui_manager){
    init_shop_screen(ui_manager.shop_screen, ui_manager.shop_screen.root);
}
void init_ui_manager(UiManager &ui_manager){
    //init ncurses 
    ui_manager.terminal = init_ncurses();

    if(handle_ncurses_fail_open(ui_manager.terminal) == 0){
        notcurses_mice_enable(ui_manager.terminal, NCMICE_BUTTON_EVENT);
        ui_manager.main_screen = notcurses_stdplane(ui_manager.terminal);
        ui_manager.garden_screen.root = create_screen_root(ui_manager.main_screen, "garden root");
        ui_manager.shop_screen.root = create_screen_root(ui_manager.main_screen, "shop root");
        //default for ui man is garden screen open
        ui_manager.open_screen = GameScreens::garden;
        hide_screen_root(ui_manager.shop_screen.root);

        Rect garden_rect = {.position {3, 20}, .size = {10, 20}};
        init_garden_screen_for_ui_manager(ui_manager, garden_rect);

        init_shop_screen_for_ui_manager(ui_manager);

        init_dialog_boxes_for_ui_manager(ui_manager);

        init_nav_cluster_for_ui_manager(ui_manager);

    } else {
        throw std::runtime_error("not curses failed to open! you're cooked! :(");
    }
}
