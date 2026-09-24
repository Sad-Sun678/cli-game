#include <notcurses/notcurses.h>
// #include <plants.h>
#include <player.h>
#include <cstdio>
#include <cstdlib>
std::string float_to_string(float value, int precision = 2) {
    std::string format = "%." + std::to_string(precision) + "f";
    char buffer[50];
    std::snprintf(buffer, sizeof(buffer), format.c_str(), value);
    return std::string(buffer);
}
struct AbsolutePosition {
    int y;
    int x;
};
struct uiInteractable{
    AbsolutePosition abs_position;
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
    AbsolutePosition position;
    std::vector<uiInteractable> buttons;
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

ncplane* init_dialog_panel_v2(ncplane* screen, DialogBox& dialog){
    struct ncplane_options dialog_plane_opts = init_ncplane_options(dialog.position.y, dialog.position.x, dialog.size.rows, dialog.size.cols, "");
    ncplane *dialog_plane = ncplane_create(screen, &dialog_plane_opts);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(dialog_plane, " ", 0, panel_color);
    ncplane_putstr_yx(dialog_plane, 0, 2, dialog.text.c_str());
    for(size_t i = 0; i < dialog.buttons.size(); ++i){
        const auto& button = dialog.buttons[i];
        ncplane_putstr_yx(dialog_plane, button.abs_position.y, button.abs_position.x, button.label.c_str());
    }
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
ncplane* init_farm_panel(ncplane* screen) {
    int rows = 10;
    int cols = 20;
    int x = 30;
    int y = 3;
    struct ncplane_options farm_plane_opts = init_ncplane_options(y, x, rows, cols, "farm");
    ncplane *farm_plane = ncplane_create(screen, &farm_plane_opts);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(farm_plane, " ", 0, panel_color);
    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            ncplane_putstr_yx(farm_plane, i, j, "#");
        }
    }

    return farm_plane;
}


bool translate_abs(ncplane* plane, AbsolutePosition &abs) {
    return ncplane_translate_abs(plane, &abs.y, &abs.x);
}

void init_dialog_buttons(DialogBox &dialog){
    AbsolutePosition yes_pos;
    AbsolutePosition no_pos;
    yes_pos.x = dialog.size.cols / 4;
    yes_pos.y = 2;

    no_pos.x = dialog.size.cols / 4 * 3;
    no_pos.y = 2;

    uiInteractable yes_button = {yes_pos, "Y", true};
    uiInteractable no_button = {no_pos, "N", true};

    dialog.buttons.push_back(yes_button);
    dialog.buttons.push_back(no_button);
}
DialogBox init_dialog_box_obj(std::string text, AbsolutePosition screen_pos){
    DialogBox dialog;
    dialog.text = text;
    dialog.size = {4, static_cast<int>(text.length()) + 4};
    dialog.position = screen_pos;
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
    ncplane* stat_panel = init_player_stat_panel(screen, player);
    ncplane* farm_plane = init_farm_panel(screen);

    ncplane_putstr_yx(screen, 0, 0, "cli-game. Click anywhere, press q to quit.");
    notcurses_render(terminal);

    bool running = true;
    bool panel_open = false;
    ncplane* dialog_panel = nullptr;
    std::string dialog_text = "Do you want to plant here?";
    DialogBox dialog = init_dialog_box_obj(dialog_text, {10, 0});
    while (running) {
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
            AbsolutePosition clicked_pos{input.y, input.x};
            if(translate_abs(stat_panel, clicked_pos) == true){
                ncplane_putstr_yx(screen, 10, 0, "Clicked on player stat panel!");
            } 
            // TODO: find a way to not repeat clicked_pos resets over and over...
            clicked_pos = {input.y, input.x};
            if(translate_abs(farm_plane,clicked_pos) == true && !panel_open){
                ncplane_putstr_yx(farm_plane, clicked_pos.y, clicked_pos.x, "X");
                dialog_panel = init_dialog_panel_v2(screen, dialog);
                panel_open = true;

            }
            if(panel_open){
                clicked_pos = {input.y, input.x};
                if(translate_abs(dialog_panel,clicked_pos) == true){
                    for(size_t i = 0; i < dialog.buttons.size(); i++){
                        if(clicked_pos.y == dialog.buttons[i].abs_position.y && clicked_pos.x == dialog.buttons[i].abs_position.x){
                            ncplane_putstr_yx(screen, 3, 0, ("You clicked " + dialog.buttons[i].label + "!").c_str());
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
