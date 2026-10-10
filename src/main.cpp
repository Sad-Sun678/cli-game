#include <notcurses/notcurses.h>
// #include <plants.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <player.h>

#include <ui_types.h>
#include <garden.h>
#include <dialog.h>
#include <ui_manager.h>
#include <game_manager.h>
#include <click_input.h>
#include <button_bindings.h>

using namespace std::chrono;

std::string float_to_string(float value, int precision = 2) {
    std::string format = "%." + std::to_string(precision) + "f";
    char buffer[50];
    std::snprintf(buffer, sizeof(buffer), format.c_str(), value);
    return std::string(buffer);
}
ncplane *init_shop_button_panel(ncplane *screen) {
    struct ncplane_options player_plane_opts = init_ncplane_options(0, 0, 3, 20, "shop_button");
    ncplane *player_plane = ncplane_create(screen, &player_plane_opts);
    
    return player_plane;
}

ncplane *init_player_stat_panel(ncplane *screen) {
    struct ncplane_options player_plane_opts = init_ncplane_options(0, 0, 3, 20, "player_stats");
    ncplane *player_plane = ncplane_create(screen, &player_plane_opts);
    
    return player_plane;
}

void draw_player_stat_panel(ncplane *player_stat_panel, const Player &player){
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    std::string weed_amount_str = "Weed: " + float_to_string(player.weed_amount, 2);    
    ncplane_putstr_yx(player_stat_panel, 0, 0, player.name.c_str());
    ncplane_putstr_yx(player_stat_panel, 1, 0, weed_amount_str.c_str());
    ncplane_putstr_yx(player_stat_panel, 2, 0, ("Money: $" + float_to_string(player.money, 2)).c_str());
    ncplane_set_base(player_stat_panel, " ", 0, panel_color);    
}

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

void show_debug_message(ncplane* main_screen, const std::string &message){
    CellPosition debug_location = {10,60};
    ncplane_putstr_yx(main_screen, debug_location.y, debug_location.x, message.c_str());
}


int main() {


    GameManager game_manager = {
        .ui_manager = {},
        .player = {"John Ouid", 0.0f, 0.0f, {}, {}}
    };
    UiManager &ui_manager = game_manager.ui_manager;
    ui_manager.position_manager = init_empty_position_manager();
    Player &player = game_manager.player;
    // Start notcurses. It takes over the terminal until notcurses_stop().
    ui_manager.terminal = init_ncurses();

    if(handle_ncurses_fail_open(ui_manager.terminal) == 0){
        notcurses_mice_enable(ui_manager.terminal, NCMICE_BUTTON_EVENT);

        // The standard plane covers the whole terminal. Everything is drawn onto planes.
        ui_manager.main_screen = notcurses_stdplane(ui_manager.terminal);

        Rect garden_rect = {.position {3, 20}, .size = {10, 20}};
        ui_manager.garden_screen.garden.garden_rect = garden_rect;
        PanelPositionData garden_panel_pos_data = {
            .game_screen = GameScreens::garden,
            .panel_name = PanelName::garden_panel,
            .panel_data = {.rect = garden_rect}
        };

        register_panel_to_position_manager(ui_manager.position_manager,garden_panel_pos_data);

        init_garden(ui_manager,ui_manager.main_screen);
        ui_manager.garden_screen.ready = true;

        struct timespec timepoint = {};

        ncplane *stat_panel = init_player_stat_panel(ui_manager.main_screen);
        

        ncplane_putstr_yx(ui_manager.main_screen, 0, 0, "cli-game. Click anywhere, press q to quit.");
        notcurses_render(ui_manager.terminal);


        std::vector<std::string> dialog_filenames = {"src/dialog_text.txt"};
        ui_manager.dialog_manager = init_dialog_manager(dialog_filenames);
        register_dialog_boxes(ui_manager.main_screen,ui_manager.dialog_manager);
        // TODO split button assignments into a handler function I call once

        // assign planting buttons
        
        std::vector<ButtonBinding> binding_vec = build_bindings(game_manager);
        for(ButtonBinding &binding : binding_vec){
            register_button_binding(ui_manager, binding);
        }

        // TODO assign harvest buttons        

        bool running = true;

        ui_manager.open_screen = GameScreens::garden;

        while (running) {
            auto now = Clock::now();
            static auto last_game_event_time = now;

            ncinput input{};
            //run game tick. 
            if (now - last_game_event_time >= milliseconds(120)) {
                last_game_event_time = now;
                //Draw
                draw_garden_panel(ui_manager.garden_screen.garden);
                draw_player_stat_panel(stat_panel,player);
                //Tick Logic
                grow_garden_plants(ui_manager.garden_screen.garden);
            }
            notcurses_render(ui_manager.terminal);

            handle_input_timout(timepoint);

            uint32_t key = notcurses_get(ui_manager.terminal, &timepoint, &input);

            if (input.evtype == NCTYPE_RELEASE) {
                continue;
            }

            if (key == 'q') {
                running = false;
            } else if (key == NCKEY_BUTTON1) {
                // input.y / input.x are the clicked cell, counted from the top-left of the terminal.
                ui_manager.clicked_pos = {input.y, input.x};
                ClickIntent click_intent = detect_ui_click_intention(ui_manager.clicked_pos, ui_manager);
                if(click_intent.target){
                    handle_intended_click(click_intent);
                }
                if (translate_abs(stat_panel, ui_manager.clicked_pos) == true) {
                    ncplane_putstr_yx(ui_manager.main_screen, 10, 0, "Clicked on player stat panel!");
                }
                handle_dialog_draws(ui_manager.dialog_manager);
            }
        }

        notcurses_stop(ui_manager.terminal);
        return EXIT_SUCCESS;
    } else {
        return EXIT_FAILURE;
    }
    
}
