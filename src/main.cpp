#include <notcurses/notcurses.h>
// #include <plants.h>
#include <player.h>
#include <cstdio>
#include <cstdlib>
#include <chrono>

using namespace std::chrono;




std::string float_to_string(float value, int precision = 2) {
    std::string format = "%." + std::to_string(precision) + "f";
    char buffer[50];
    std::snprintf(buffer, sizeof(buffer), format.c_str(), value);
    return std::string(buffer);
}
struct CellPosition {
    int y;
    int x;
};
struct UiInteractable{
    CellPosition position_in_panel;
    std::string label;
    bool enabled;
};
struct Size {
    int rows;
    int cols;
};
struct DialogBox{
    std::string text;
    Size size;
    CellPosition position_on_screen;
    std::vector<UiInteractable> buttons;
    ncplane* panel;
};
struct ncplane_options init_ncplane_options(int y, int x, int rows, int cols, const char* name) {
    struct ncplane_options opts = {
        .y = y,
        .x = x,
        .rows = static_cast<unsigned>(rows),
        .cols = static_cast<unsigned>(cols),
        .userptr = nullptr,
        .name = name,
        .resizecb = nullptr,
        .flags = 0,
        .margin_b = 0,
        .margin_r = 0
    };
    return opts;
}
struct Plot{
    CellPosition position;
    Pot pot;
    int index;
    bool occupied;
};
struct Garden {
    std::vector<std::vector<Plot>> plots;
};
void init_garden(int rows, int cols, Garden& garden){
    garden.plots.resize(rows, std::vector<Plot>(cols));
    for(int i = 0; i < rows; ++i){
        for(int j = 0; j < cols; ++j){
            garden.plots[i][j].position = {i, j};
            garden.plots[i][j].index = 0;
            garden.plots[i][j].occupied = false;
        }
    }
}
ncplane* init_dialog_panel_v2(ncplane* screen, DialogBox& dialog){
    struct ncplane_options dialog_plane_opts = init_ncplane_options(dialog.position_on_screen.y, dialog.position_on_screen.x, dialog.size.rows, dialog.size.cols, "");
    ncplane *dialog_plane = ncplane_create(screen, &dialog_plane_opts);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(dialog_plane, " ", 0, panel_color);
    ncplane_putstr_yx(dialog_plane, 0, 2, dialog.text.c_str());
    for(size_t i = 0; i < dialog.buttons.size(); ++i){
        const auto& button = dialog.buttons[i];
        ncplane_putstr_yx(dialog_plane, button.position_in_panel.y, button.position_in_panel.x, button.label.c_str());
    }
    dialog.panel = dialog_plane;
    return dialog_plane;
}

ncplane* init_player_stat_panel(ncplane* screen, const Player& player) {
    struct ncplane_options player_plane_opts = init_ncplane_options(0, 0, 3, 20, "player_stats");
    ncplane *player_plane = ncplane_create(screen, &player_plane_opts);
    std::string weed_amount_str = "Weed: " + float_to_string(player.weed_amount, 2);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);

    ncplane_putstr_yx(player_plane, 0, 0, player.name.c_str());
    ncplane_putstr_yx(player_plane, 1, 0, weed_amount_str.c_str());
    ncplane_putstr_yx(player_plane, 2, 0, ("Money: $" + float_to_string(player.money, 2)).c_str());

    ncplane_set_base(player_plane, " ", 0, panel_color);
    return player_plane;
}

ncplane* init_garden_panel(ncplane* screen, const Garden& garden) {
    int rows = garden.plots.size();
    int cols = rows > 0 ? garden.plots[0].size() : 0;
    int x = 30;
    int y = 3;
    struct ncplane_options garden_plane_opts = init_ncplane_options(y, x, rows, cols, "garden");
    ncplane *garden_plane = ncplane_create(screen, &garden_plane_opts);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(garden_plane, " ", 0, panel_color);
    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            const auto& plot = garden.plots[i][j];
            ncplane_putstr_yx(garden_plane, i, j, plot.occupied ? "#" : ".");
            if(plot.occupied) {
                switch(plot.pot.plant.lifecycle){
                    case Lifecycle::seedling:
                        ncplane_putstr_yx(garden_plane, i, j, "S");
                        break;
                    case Lifecycle::vegitative:
                        ncplane_putstr_yx(garden_plane, i, j, "V");
                        break;
                    case Lifecycle::preflower:
                        ncplane_putstr_yx(garden_plane, i, j, "P");
                        break;
                    case Lifecycle::flowering:
                        ncplane_putstr_yx(garden_plane, i, j, "F");
                        break;
                    case Lifecycle::harvest:
                        ncplane_putstr_yx(garden_plane, i, j, "H");
                        break;
                    default:
                        ncplane_putstr_yx(garden_plane, i, j, "?");
                        break;
                }
            }
        }
    }

    return garden_plane;
}


bool translate_abs(ncplane* plane, CellPosition &position) {
    return ncplane_translate_abs(plane, &position.y, &position.x);
}

void init_dialog_buttons(DialogBox &dialog){
    CellPosition yes_pos;
    CellPosition no_pos;
    yes_pos.x = dialog.size.cols / 4;
    yes_pos.y = 2;

    no_pos.x = dialog.size.cols / 4 * 3;
    no_pos.y = 2;

    UiInteractable yes_button = {yes_pos, "Y", true};
    UiInteractable no_button = {no_pos, "N", true};

    dialog.buttons.push_back(yes_button);
    dialog.buttons.push_back(no_button);
}
void handle_planting_interaction(DialogBox &dialog, CellPosition clicked_pos, Garden &garden, CellPosition pending_plot) {
    for (const auto& button : dialog.buttons) {
        if (clicked_pos.x == button.position_in_panel.x && clicked_pos.y == button.position_in_panel.y) {
            if (button.label == "Y") {
                // Handle "Yes" interaction
                garden.plots[pending_plot.y][pending_plot.x].occupied = true;
                Pot debug_pot = init_debug_pot();
                garden.plots[pending_plot.y][pending_plot.x].pot = debug_pot;
            } else if (button.label == "N") {
                // Handle "No" interaction
            }
        }
    }
    ncplane_destroy(dialog.panel);
    dialog.panel = nullptr;
}
DialogBox init_dialog_box_obj(std::string text, CellPosition screen_pos){
    DialogBox dialog;
    dialog.text = text;
    dialog.size = {4, static_cast<int>(text.length()) + 4};
    dialog.position_on_screen = screen_pos;
    dialog.panel = nullptr;
    init_dialog_buttons(dialog);
    return dialog;
}

int main() {
    // Start notcurses. It takes over the terminal until notcurses_stop().
    notcurses_options options{};
    options.flags = NCOPTION_SUPPRESS_BANNERS;
    notcurses* terminal = notcurses_init(&options, nullptr);
    if (terminal == nullptr) {
        std::fprintf(stderr, "notcurses_init failed\n");
        return EXIT_FAILURE;
    }
    
    // Ask for mouse click events. Without this, clicks never arrive as input.
    notcurses_mice_enable(terminal, NCMICE_BUTTON_EVENT);

    // The standard plane covers the whole terminal. Everything is drawn onto planes.
    ncplane* screen = notcurses_stdplane(terminal);

    Player player = {"John Ouid", 0.0f, 0.0f, {}};
    Garden garden; 
    init_garden(10, 20, garden);
    ncplane* stat_panel = init_player_stat_panel(screen, player);
    ncplane* farm_plane = init_garden_panel(screen, garden);

    ncplane_putstr_yx(screen, 0, 0, "cli-game. Click anywhere, press q to quit.");
    notcurses_render(terminal);
    CellPosition pending_plot;

    bool running = true;
    bool panel_open = false;
    ncplane* dialog_panel = nullptr;
    std::string dialog_text = "Do you want to plant here?";
    DialogBox dialog = init_dialog_box_obj(dialog_text, {10, 0});
    Pot debug_pot = init_debug_pot();
    while (running) {
        auto now = Clock::now();
        static auto last_game_event_time = now;
        
        ncinput input{};
        uint32_t key = notcurses_get_blocking(terminal, &input);

        // Most keys and clicks send a press and a release. Only act on the press.
        if (input.evtype == NCTYPE_RELEASE) {
            continue;
        }

        if (key == 'q') {
            running = false;
        } else if (key == NCKEY_BUTTON1) {

            // input.y / input.x are the clicked cell, counted from the top-left of the terminal.
            CellPosition clicked_pos{input.y, input.x};
            if(translate_abs(stat_panel, clicked_pos) == true){
                ncplane_putstr_yx(screen, 10, 0, "Clicked on player stat panel!");
            } 
            // TODO: find a way to not repeat clicked_pos resets over and over...
            clicked_pos = {input.y, input.x};
            if(translate_abs(farm_plane,clicked_pos) == true && !panel_open){
                ncplane_putstr_yx(farm_plane, clicked_pos.y, clicked_pos.x, "X");
                pending_plot = clicked_pos;
                dialog_panel = init_dialog_panel_v2(screen, dialog);
                panel_open = true;

            }
            if(panel_open){
                clicked_pos = {input.y, input.x};
                if(translate_abs(dialog_panel,clicked_pos) == true){
                    handle_planting_interaction(dialog, clicked_pos, garden, pending_plot);
                    farm_plane = init_garden_panel(screen, garden);
                    panel_open = false;
                }
            }

            //game events
            if(now - last_game_event_time >= seconds(1)) {
                last_game_event_time = now;
                
                for(size_t i = 0; i < garden.plots.size(); ++i){
                    for(size_t j = 0; j < garden.plots[i].size(); ++j){
                        Plot &plot = garden.plots[i][j];
                        if(plot.occupied){
                            grow_plant(plot.pot.plant);
                            farm_plane = init_garden_panel(screen, garden);
                        }
                    }
                }
            }
            notcurses_render(terminal);
            
        }
    }
    notcurses_stop(terminal);
    return EXIT_SUCCESS;
}
