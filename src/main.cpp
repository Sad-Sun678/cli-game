#include <notcurses/notcurses.h>
// #include <plants.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <player.h>
#include <stdexcept>
#include <unordered_map>
#include <variant>
#include<stdexcept>

#include <ui_types.h>
#include <garden.h>
#include <dialog.h>
#include <ui_manager.h>
#include <click_input.h>

using namespace std::chrono;

enum class Manager{
    ui_manager,
    dialog_manager,
    garden_screen
};

struct DialogComponents{
    Manager parent_manager;
    int index;
    Prompt dialog_key;
};

struct GardenPlotComponents{
    Manager parent_manager;
    CellPosition button_pos;
};

struct ButtonBinding{
    std::variant<DialogComponents, GardenPlotComponents> button_variant;
    std::function<void()> function = [](){};
};

std::string float_to_string(float value, int precision = 2) {
    std::string format = "%." + std::to_string(precision) + "f";
    char buffer[50];
    std::snprintf(buffer, sizeof(buffer), format.c_str(), value);
    return std::string(buffer);
}

ncplane *init_player_stat_panel(ncplane *screen, const Player &player) {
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

void register_lambda_to_button(GardenScreen &garden_screen, ButtonBinding &button_binding){
    if(std::holds_alternative<GardenPlotComponents>(button_binding.button_variant)){
        GardenPlotComponents &garden_components = std::get<GardenPlotComponents>(button_binding.button_variant);
        get_plot_at(garden_screen.garden,garden_components.button_pos).plot_button.on_click = button_binding.function;
    }
};

void register_lambda_to_button(DialogManager &dialog_manager, ButtonBinding &button_binding){
    if(std::holds_alternative<DialogComponents>(button_binding.button_variant)){
        DialogComponents &dialog_components = std::get<DialogComponents>(button_binding.button_variant);
        dialog_manager.dialog_box.at(GameScreens::garden).at(dialog_components.dialog_key).buttons[dialog_components.index].on_click = button_binding.function;        
    }
    
};

bool garden_button_pos_at_default(CellPosition garden_button_pos){
    switch(garden_button_pos.x){
        case(-1) : {return true;}
    } 
    switch(garden_button_pos.y){
        case(-1) : {return true;}
    }
    return false;
}
//Todo make an object to tag which branch the regester should execute on instead of running through all of them.
void assign_button_function(UiManager &ui_manager, ButtonBinding &button_binding){
    GardenScreen &garden_screen = ui_manager.garden_screen;
    DialogManager &dialog_manager = ui_manager.dialog_manager;

    if(std::holds_alternative<GardenPlotComponents>(button_binding.button_variant)){
        register_lambda_to_button(garden_screen, button_binding);
    } else if(std::holds_alternative<DialogComponents>(button_binding.button_variant)){
        register_lambda_to_button(dialog_manager, button_binding);
    }

}
void show_debug_message(ncplane* main_screen, const std::string &message){
    CellPosition debug_location = {10,60};
    ncplane_putstr_yx(main_screen, debug_location.y, debug_location.x, message.c_str());
}


void assign_planting_prompt_functions(DialogBox &dialog_box, GardenScreen &garden_screen, ButtonBinding &binding){
    if(std::holds_alternative<DialogComponents>(binding.button_variant)){
        DialogComponents &dialog_components = std::get<DialogComponents>(binding.button_variant);

        dialog_components.dialog_key = dialog_box.key;

        if(dialog_components.index == 0){
            binding.function = [&garden_screen, &dialog_box](){handle_planting_dialog_choice_yes(garden_screen.garden,garden_screen.pending_plot,dialog_box);};
            
        } else if (dialog_components.index == 1){
            binding.function = [&garden_screen, &dialog_box](){handle_planting_dialog_choice_no(garden_screen.garden,garden_screen.pending_plot,dialog_box);};
        } else {
            binding.function = [](){};
        }
    }
}

DialogComponents build_dialog_components(const Manager &parent_manager, const Prompt &dialog_key, const int &index){

    DialogComponents dialog_components = {
        .parent_manager = parent_manager,
        .index = index,
        .dialog_key = dialog_key,
    };

    return dialog_components;
}

GardenPlotComponents build_garden_components(const Manager &parent_manager, CellPosition &button_pos){

    GardenPlotComponents garden_plot_components = {
        .parent_manager = parent_manager,
        .button_pos = button_pos
    };

    return garden_plot_components;
}

ButtonBinding fill_dialog_button_binding(DialogComponents &dialog_components){

    ButtonBinding binding = {
        .button_variant = dialog_components
    };
    
    return binding;
}

ButtonBinding fill_garden_plot_binding(GardenPlotComponents &garden_plot_components){
    
    ButtonBinding binding = {
        .button_variant = garden_plot_components
    };

    return binding;
}


void assign_dialog_box_button(ButtonBinding &binding, DialogBox &dialog_box, GardenScreen &garden_screen){
    if(std::holds_alternative<GardenPlotComponents>(binding.button_variant)){

    }
    if(std::holds_alternative<DialogComponents>(binding.button_variant)){
        DialogComponents &dialog_components = std::get<DialogComponents>(binding.button_variant);
        if(dialog_components.dialog_key == Prompt::planting_prompt){
            assign_planting_prompt_functions(dialog_box,garden_screen,binding);
        } else {
            // assign harvest functions 
        }
    }
}

std::vector<ButtonBinding> build_bindings(UiManager &ui_manager){
    std::vector<ButtonBinding> binding_vec; 
    GardenScreen &garden_screen = ui_manager.garden_screen;
    DialogManager &dialog_manager = ui_manager.dialog_manager;

    for(auto& [parent_screen_key, dialog_map] : dialog_manager.dialog_box){

        for(auto& [dialog_box_key, dialog_box] : dialog_map){

            std::vector<DialogComponents> dialog_component_vector;
            std::vector<GardenPlotComponents> garden_component_vector;

            for(size_t i = 0; i < dialog_box.buttons.size(); i++){
                dialog_component_vector.push_back(build_dialog_components(Manager::dialog_manager,dialog_box_key,static_cast<int>(i))); 
            }

            for(DialogComponents dialog_component : dialog_component_vector){
                ButtonBinding binding = fill_dialog_button_binding(dialog_component);
                assign_dialog_box_button(binding, dialog_box, garden_screen);
                binding_vec.push_back(binding);

            }

        }
    }

    return binding_vec;

}

// void bind_buttons(UiManager &ui_manager, ButtonBinding &binding){
//     if(std::holds_alternative<DialogComponents>(binding.button_variant)){
//         DialogComponents &dialog_components = std::get<DialogComponents>(binding.button_variant);
//         assign_dialog_box_button(
//     }
//     if(std::holds_alternative<GardenPlotComponents>(binding.button_variant)){

//     }
// }

int main() {


    UiManager ui_manager;
    // Start notcurses. It takes over the terminal until notcurses_stop().
    ui_manager.terminal = init_ncurses();

    if(handle_ncurses_fail_open(ui_manager.terminal) == 0){
        notcurses_mice_enable(ui_manager.terminal, NCMICE_BUTTON_EVENT);

        // The standard plane covers the whole terminal. Everything is drawn onto planes.
        ui_manager.main_screen = notcurses_stdplane(ui_manager.terminal);

        Player player = {"John Ouid", 0.0f, 0.0f, {}};
        GardenRect garden_rect = {.position {3, 20}, .garden_size = {10, 20}};
        ui_manager.garden_screen.garden.garden_rect = garden_rect;


        init_garden(ui_manager,ui_manager.main_screen);
        ui_manager.garden_screen.ready = true;

        struct timespec timepoint = {};

        ncplane *stat_panel = init_player_stat_panel(ui_manager.main_screen, player);

        ncplane_putstr_yx(ui_manager.main_screen, 0, 0, "cli-game. Click anywhere, press q to quit.");
        notcurses_render(ui_manager.terminal);


        std::vector<std::string> dialog_filenames = {"src/dialog_text.txt"};
        ui_manager.dialog_manager = init_dialog_manager(dialog_filenames);
        register_dialog_boxes(ui_manager.main_screen,ui_manager.dialog_manager);
        // TODO split button assignments into a handler function I call once

        // assign planting buttons
        
        std::vector<ButtonBinding> binding_vec = build_bindings(ui_manager);
        for(ButtonBinding &binding : binding_vec){
            assign_button_function(ui_manager, binding);
        }

        // TODO assign harvest buttons        

        bool running = true;

        ui_manager.open_screen = GameScreens::garden;

        while (running) {
            auto now = Clock::now();
            static auto last_game_event_time = now;

            ncinput input{};
            // game events
            if (now - last_game_event_time >= milliseconds(120)) {
                last_game_event_time = now;
                draw_garden_panel(ui_manager.garden_screen.garden);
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
