#include <notcurses/notcurses.h>
// #include <plants.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <player.h>

#include <ui_types.h>
#include <garden.h>
#include <dialog.h>
#include <ui_manager.h>
#include <game_manager.h>
#include <click_input.h>
#include <button_bindings.h>
#include <shop_screen.h>
#include <stat_panel.h>

using namespace std::chrono;

void draw_nav_cluster(UiManager &ui_manager){
    for(auto i = ui_manager.nav_cluster.nav_planes.begin(); i != ui_manager.nav_cluster.nav_planes.end(); i ++ ){
        NavOption &nav_option = i -> second;
        int label_x = calculate_centered_x(nav_option.rect.size.cols, static_cast<int>(nav_option.label.length()));
        ncplane_putstr_yx(nav_option.plane, 0, label_x, nav_option.label.c_str());
        ncplane_set_base(nav_option.plane, " ", 0, nav_option.background_color);
    }
};

void draw_shop_screen(UiManager &ui_manager){
    //top level draw function. all shop draws are to be called from within here. 29-OCT-26
    ShopCluster &cluster = ui_manager.shop_screen.shop_cluster;
    draw_action_buttons(cluster);
    draw_sell_amount_increment_buttons(cluster);
    draw_sell_counter(cluster);
}

// void draw_seed_option_buttons(GardenScreen &garden_screen){
//     for(SeedOption &option : garden_screen.seeds_menu.plantable_seeds){
//         bool is_selected = option.player_pouch_index == 
//         if(option.is_selected){
//             ncplane_set_base(option.panel, " ", 0, garden_screen.seeds_menu.layout.selected_color);
//         } else {
//             ncplane_set_base(option.panel, " ", 0 , garden_screen.seeds_menu.layout.background_color);
//         }
        
//         CellPosition label_pos = {
//             .y = calculate_centered_x(option.rect.size.rows, 1),
//             .x = calculate_centered_x(option.rect.size.cols, static_cast<int>(option.seed.name.length())) 
//         };
//         ncplane_putstr_yx(option.panel, label_pos.y, label_pos.x, option.seed.name.c_str());
//     }
// }

void show_debug_message(ncplane* main_screen, const std::string &message){
    CellPosition debug_location = {10,60};
    ncplane_putstr_yx(main_screen, debug_location.y, debug_location.x, message.c_str());
}
void wipe_shop_screen(UiManager &ui_manager){
    SellCluster &cluster = ui_manager.shop_screen.shop_cluster.sell_options;
    SellCounter &counter = ui_manager.shop_screen.shop_cluster.sell_options.counter;
    for(auto iter = cluster.button_cluster.begin(); iter != cluster.button_cluster.end(); iter++){
        wipe_plane(iter ->second.panel);
    }
    for(auto &it : cluster.increment_cluster.amount_buttons){
        wipe_plane(it.panel);
    }
    wipe_plane(counter.panel);
    
}
void run_game_tick(std::chrono::_V2::steady_clock::time_point &now, std::chrono::_V2::steady_clock::time_point &last_event_time, GameManager &game_manager, ncplane* stat_panel){
    //TODO 
    //REMOVE STAT PANEL FROM SIG AND HAVE UI MANAGER TRACK IT FROM THE GARDENSCREEN MANAGER
    UiManager &ui_manager = game_manager.ui_manager;
    Player &player = game_manager.player;
    InventoryDisplay &inventory_display = ui_manager.shop_screen.shop_cluster.inventory_display;


    if (now - last_event_time >= milliseconds(120)) {
        last_event_time = now;
        //Draw
        wipe_plane(ui_manager.garden_screen.garden.panel);

        switch(ui_manager.open_screen){
            case(GameScreens::garden):{
                draw_garden_panel(ui_manager.garden_screen.garden);
                draw_seed_option_buttons(ui_manager.garden_screen);
                draw_player_stat_panel(stat_panel,player);
                std::string active_garden_seed_idx = std::to_string(ui_manager.garden_screen.garden.active_seed_index);
                std::string debug_string = "Active Index: " + active_garden_seed_idx;
                push_debug_text(debug_string,{20,30},ui_manager.garden_screen.root);
                break;
            }
            case(GameScreens::shop):{
                refresh_inventory_display(inventory_display, player, ui_manager.shop_screen.root);

                wipe_shop_screen(ui_manager);

                draw_player_stat_panel(stat_panel,player);
                draw_shop_screen(ui_manager);
                draw_inventory_display(inventory_display);

                break;
            }
            case(GameScreens::none):{
                break;
            }
        }
        draw_nav_cluster(ui_manager);
        //Tick Logic
        grow_garden_plants(ui_manager.garden_screen.garden);
    }
}
Player create_player(){
    Player player;
    player.name = "John Ouid";
    player.money = 0.0f;
    player.weed_amount = 0.0f;
    player.seed_pouch = {};
    player.harvest_vector = {};
    return player;
}
void push_debug_seed(std::vector<Seed> &seed_pouch, Seed &seed){
    seed_pouch.push_back(seed);
}
void handle_input_timeout(timespec &timepoint) {
    long timeout = 120000000;
    long cap = 1000000000;
    clock_gettime(CLOCK_MONOTONIC, &timepoint);
    if (timepoint.tv_nsec + timeout >= cap) {
        timepoint.tv_nsec -= cap;
        timepoint.tv_sec += 1;
    }
    timepoint.tv_nsec += timeout;
}


int main() {

    Seed debug_seed;
    debug_seed.name = "Debug_Seed";

    GameManager game_manager;
    game_manager.player = create_player();
    for(int i = 0; i < 2; i++){
        push_debug_seed(game_manager.player.seed_pouch, debug_seed);        
    };
    
    
    UiManager &ui_manager = game_manager.ui_manager;
    init_ui_manager(ui_manager, game_manager.player);
    // Done here, not in init_shop_screen, because the sell button needs the player and economy,
    // which UiManager can't see. All live in game_manager, so the lambdas' references stay valid.
    assign_shop_button_actions(game_manager);


    if(handle_ncurses_fail_open(ui_manager.terminal) == 0){
        struct timespec timepoint = {};

        ncplane *stat_panel = init_player_stat_panel(ui_manager.main_screen);
        // ncplane *shop_button_panel = init_shop_button_panel(ui_manager.main_screen);

        ncplane_putstr_yx(ui_manager.main_screen, 0, 50,"cli-game. Click anywhere, press q to quit.");
        notcurses_render(ui_manager.terminal);

        // TODO split button assignments into a handler function I call once

        // assign planting buttons
        
        std::vector<ButtonBinding> binding_vec = build_bindings(game_manager);
        for(ButtonBinding &binding : binding_vec){
            register_button_binding(ui_manager, binding);
        }

        bool running = true;

        while (running) {
            auto now = Clock::now();
            static auto last_game_event_time = now;

            ncinput input{};
            //run game tick. 
            run_game_tick(now, last_game_event_time, game_manager, stat_panel);

            notcurses_render(ui_manager.terminal);

            handle_input_timeout(timepoint);

            uint32_t key = notcurses_get(ui_manager.terminal, &timepoint, &input);

            if (input.evtype == NCTYPE_RELEASE) {
                continue;
            }

            if (key == 'q') {
                running = false;
            } else if (key == NCKEY_BUTTON1) {
                // input.y / input.x are the clicked cell, counted from the top-left of the terminal.
                ui_manager.clicked_pos = {input.y, input.x};
                handle_click(ui_manager, ui_manager.clicked_pos);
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
