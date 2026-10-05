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

using namespace std::chrono;

enum class GameScreens{
    garden
};

enum class InteractionType{
    garden_panel,
    dialog_panel,
    none
};

enum class Manager{
    ui_manager,
    dialog_manager,
    garden_screen
};

enum class Prompt{
    planting_prompt,
    harvest_prompt,
    none
};

Prompt string_to_prompt(std::string &string){
        if(string == "planting_prompt"){
            return Prompt::planting_prompt;
        }
        if(string == "harvest_prompt"){
            return Prompt::harvest_prompt;
        }
        else{
            std::string bad_key = string;
            throw std::runtime_error ("Unknown prompt key in dialog file: " + bad_key);
        }
}

struct CellPosition {
    int y;
    int x;
};

struct UiInteractable {
    CellPosition position_in_panel;
    std::string label;
    bool enabled;
    std::function<void()> on_click = [](){};
};

struct GardenInteractionValues{
    GameScreens parent_screen;
    std::string child_box;
};
struct DialogInteractionValues{
    GameScreens parent_screen;
    Prompt child_dialog_box;
};

struct InteractionKeys{
    DialogInteractionValues dialog_interaction_value;
    GardenInteractionValues garden_interaction_value;
    InteractionType interaction_type;
};


struct ClickedPlane {
    ncplane *plane;
    InteractionKeys interaction_keys;
    int button_index = -1;
    bool hit = false;
    CellPosition clicked_pos;
};

struct Size {
    int rows;
    int cols;
};

struct DialogBox {
    std::string text;
    Size size;
    CellPosition position_on_screen;
    std::vector<UiInteractable> buttons;
    ncplane *panel;
    bool open = false;
    Prompt key;
};

struct TextStorage {
    std::unordered_map<GameScreens, std::unordered_map<std::string,std::string>> nested_text_map;
};

struct DialogManager {
    std::unordered_map<GameScreens, std::unordered_map<Prompt, DialogBox>> dialog_box;
    std::vector<TextStorage> game_text;
};

struct Plot {
    CellPosition position;
    Pot pot;
    int index;
    bool occupied;
    bool selected;
    UiInteractable plot_button;
};

struct GardenRect{
    CellPosition position;
    Size garden_size;
};

struct Garden {
    std::vector<std::vector<Plot>> plots;
    ncplane *panel;
    GardenRect garden_rect;
};

struct GardenScreen{
    Garden garden;
    GameScreens key = GameScreens::garden;
    CellPosition pending_plot;
    bool assigned_to_manager = false;
    bool ready = false;
};

struct UiManager{
    GardenScreen garden_screen;
    DialogManager dialog_manager;
    GameScreens open_screen;
    ncplane *main_screen;
    notcurses *terminal;
    CellPosition clicked_pos;
    bool screens_ready;
};

struct ClickIntent {
    Prompt key;
    const UiInteractable *target = nullptr;
    InteractionType interaction_type = InteractionType::none;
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

struct ncplane_options init_ncplane_options(int y, int x, int rows, int cols, const char *name) {
    struct ncplane_options opts = {.y = y,
                                   .x = x,
                                   .rows = static_cast<unsigned>(rows),
                                   .cols = static_cast<unsigned>(cols),
                                   .userptr = nullptr,
                                   .name = name,
                                   .resizecb = nullptr,
                                   .flags = 0,
                                   .margin_b = 0,
                                   .margin_r = 0};
    return opts;
}


void resolve_plant_icons(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            const auto &plot = garden.plots[i][j];
            int _y = static_cast<int>(i);
            int _x = static_cast<int>(j);
            if (plot.occupied) {

                switch (plot.pot.plant.lifecycle) {

                case Lifecycle::seedling:
                    ncplane_putstr_yx(garden.panel, _y, _x, "S");
                    break;
                case Lifecycle::vegitative:
                    ncplane_putstr_yx(garden.panel, _y, _x, "V");
                    break;
                case Lifecycle::preflower:
                    ncplane_putstr_yx(garden.panel, _y, _x, "P");
                    break;
                case Lifecycle::flowering:
                    ncplane_putstr_yx(garden.panel, _y, _x, "F");
                    break;
                case Lifecycle::harvest:
                    ncplane_putstr_yx(garden.panel, _y, _x, "H");
                    break;
                default:
                    ncplane_putstr_yx(garden.panel, _y, _x, "?");
                    break;
                }
            } else {
                ncplane_putstr_yx(garden.panel, _y, _x, ".");
            }
        }
    }
}

void fill_garden_with_plots(int rows, int cols, Garden &garden) {
    garden.plots.resize(rows, std::vector<Plot>(cols));
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            garden.plots[i][j].position = {i, j};
            garden.plots[i][j].index = 0;
            garden.plots[i][j].occupied = false;
            garden.plots[i][j].selected = false;
        }
    }
}

void draw_garden_panel(Garden &garden) {
    ncplane_erase(garden.panel);
    u_int64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    // TODO Move set base to init v2
    ncplane_set_base(garden.panel, ".", 0, panel_color);
    resolve_plant_icons(garden);
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            auto &plot = garden.plots[i][j];

            if (plot.selected) {
                ncplane_putstr_yx(garden.panel, static_cast<int>(i), static_cast<int>(j), "X");
            }
        }
    }
}

Plot& get_plot_at(Garden &garden, const CellPosition &cell_position){
    return garden.plots[cell_position.y][cell_position.x];
}

bool check_if_any_plots_selected(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            if (garden.plots[i][j].selected) {
                return true;
            }
        }
    }
    return false;
}

void set_plot_at_selected_true(UiManager &ui_manager, CellPosition &cell_position){
    get_plot_at(ui_manager.garden_screen.garden, cell_position).selected = true;
}

bool translate_abs(ncplane *plane, CellPosition &position) {
    return ncplane_translate_abs(plane, &position.y, &position.x);
}

void deselect_plot(Garden &garden, CellPosition selected_plot) {
    garden.plots[selected_plot.y][selected_plot.x].selected = false;
}

void deselect_all_plots(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            deselect_plot(garden, {static_cast<int>(i), static_cast<int>(j)});
        }
    }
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

void prompt_harvest_if_ready(UiManager &ui_manager, Plot &selected_plot){
    DialogManager &dialog_manager = ui_manager.dialog_manager; 
    if(selected_plot.occupied && !dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::harvest_prompt).open){
        handle_harvest_prompt_display(ui_manager, selected_plot);
    }
}

void prompt_plant_if_allowed(DialogManager &dialog_manager){
    if (!dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::planting_prompt).open){
        dialog_manager.dialog_box.at(GameScreens::garden).at(Prompt::planting_prompt).open = true;
    }
}

void handle_plot_button_click(UiManager &ui_manager){
    Garden &garden = ui_manager.garden_screen.garden;
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    // Already translated to garden-panel coordinates by the hit-test in build_click_intent.
    CellPosition &pending_plot = ui_manager.garden_screen.pending_plot;

    if ( !check_if_any_plots_selected(garden)){
        Plot &selected_plot = get_plot_at(garden, pending_plot);
        set_plot_at_selected_true(ui_manager,pending_plot);
        if(selected_plot.occupied){
            prompt_harvest_if_ready(ui_manager, selected_plot);
        } else {
            prompt_plant_if_allowed(dialog_manager);
        }
    }
}
std::vector<UiInteractable> build_plot_interactables(UiManager &ui_manager){
    std::vector<UiInteractable> plot_button_vector;
    UiInteractable plot_button;
    plot_button.enabled = true;

    plot_button.on_click = [&ui_manager](){handle_plot_button_click(ui_manager);};

    Garden &garden = ui_manager.garden_screen.garden;

    for(size_t i = 0; i < garden.plots.size(); i++){

        for(size_t j = 0; j < garden.plots[i].size(); j++){

            plot_button.position_in_panel = {static_cast<int>(i),static_cast<int>(j)};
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

void init_garden_panel(ncplane *screen, Garden &garden) {
    int rows = static_cast<int>(garden.plots.size());
    int cols = rows > 0 ? static_cast<int>(garden.plots[0].size()) : 0;
    struct ncplane_options garden_plane_opts = init_ncplane_options(garden.garden_rect.position.y, garden.garden_rect.position.x, rows, cols, "garden");
    ncplane *garden_plane = ncplane_create(screen, &garden_plane_opts);
    garden.panel = garden_plane;
    draw_garden_panel(garden);
}

void init_garden(UiManager &ui_manager, ncplane *screen){
    GardenRect &garden_rect = ui_manager.garden_screen.garden.garden_rect;
    Size &garden_size = garden_rect.garden_size;
    Garden garden;
    fill_garden_with_plots(garden_size.rows, garden_size.cols,garden);
    garden.garden_rect = garden_rect;
    init_garden_panel(screen,garden);
    ui_manager.garden_screen.garden = garden;
    init_garden_interactables(ui_manager);
}

bool validate_dialog_key(std::string &key_string, TextStorage &text_storage){
    for(auto& nested_map : text_storage.nested_text_map){
        for(auto& dialog_map : nested_map.second){
            if(dialog_map.first == key_string){
                return true;
            }
        }
    }
    return false; 
}

void init_dialog_panel(ncplane *screen, DialogBox &dialog) {
    struct ncplane_options dialog_plane_opts =
        init_ncplane_options(dialog.position_on_screen.y, dialog.position_on_screen.x,
                             dialog.size.rows, dialog.size.cols, "");
    ncplane *dialog_plane = ncplane_create(screen, &dialog_plane_opts);
    dialog.panel = dialog_plane;
}

void draw_dialog_panel(DialogBox &dialog) {
    uint64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(dialog.panel, " ", 0, panel_color);
    ncplane_putstr_yx(dialog.panel, 0, 2, dialog.text.c_str());
    for (size_t i = 0; i < dialog.buttons.size(); i++) {
        const auto &button = dialog.buttons[i];
        ncplane_putstr_yx(dialog.panel, button.position_in_panel.y, button.position_in_panel.x,
                          button.label.c_str());
    }
    ncplane_move_top(dialog.panel);
}

// Turns the screen name at the start of a dialog file line into its GameScreens value.
GameScreens screen_from_name(const std::string &screen_name) {
    if (screen_name == "garden") {
        return GameScreens::garden;
    }
    throw std::runtime_error("Unknown screen name in dialog file: " + screen_name);
}

TextStorage init_text_storage(const std::string &filename) {
    TextStorage text_storage;
    std::ifstream dialog_file(filename);
    std::string buffer;
    if (dialog_file.is_open()) {
        while (std::getline(dialog_file, buffer)) {
            if(buffer.find('|') != std::string::npos && buffer.find('=') != std::string::npos){
                //dialog file schema is { screen_name|prompt_key=text_value } substringing matches this. it looks fugly. may refactor OCT 1 2026
                size_t first_delim_pos = buffer.find('|');
                size_t second_delim_pos = buffer.find('=');
                GameScreens screen_key = screen_from_name(buffer.substr(0, first_delim_pos));
                size_t prompt_key_start = first_delim_pos + 1;
                size_t prompt_key_length = second_delim_pos - prompt_key_start;
                std::string prompt_key = buffer.substr(prompt_key_start, prompt_key_length);
                std::string prompt_value = buffer.substr(second_delim_pos + 1);
                text_storage.nested_text_map[screen_key][prompt_key] = prompt_value;
            }
        }
    }
    else {
        throw std::runtime_error("Dialog text file failed to open.");
    }

    return text_storage;
}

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

void init_dialog_buttons(DialogBox &dialog) {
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

void hide_dialog_panel(DialogBox &dialog) {
    ncplane_move_bottom(dialog.panel);
    ncplane_erase(dialog.panel);
    dialog.open = false;
}

int get_clicked_dialog_button_index(DialogBox &dialog, CellPosition clicked_pos) {
    int index_clicked = -1;
    for (size_t i = 0; i < dialog.buttons.size(); i++) {
        if (dialog.buttons[i].enabled) {
            const UiInteractable &button = dialog.buttons[i];
            if (clicked_pos.x == button.position_in_panel.x &&
                clicked_pos.y == button.position_in_panel.y) {
                index_clicked = static_cast<int>(i);
            }
        }
    }
    return index_clicked;
};



void handle_planting_dialog_choice_yes(Garden &garden, CellPosition pending_plot, DialogBox &dialog) {
    garden.plots[pending_plot.y][pending_plot.x].occupied = true;
    Pot debug_pot = init_debug_pot();
    garden.plots[pending_plot.y][pending_plot.x].pot = debug_pot;
    deselect_plot(garden, pending_plot);
    hide_dialog_panel(dialog);
}
void handle_planting_dialog_choice_no(Garden &garden, CellPosition pending_plot, DialogBox &dialog) {
    deselect_plot(garden, pending_plot);
    hide_dialog_panel(dialog);
}

void handle_input_timout(timespec &timepoint) {
    long timeout = 120000000;
    long cap = 1000000000;
    clock_gettime(CLOCK_MONOTONIC, &timepoint);
    if (timepoint.tv_nsec + timeout >= cap) {
        timepoint.tv_nsec -= cap;
        timepoint.tv_sec += 1;
    }
    timepoint.tv_nsec += timeout;
}

DialogBox init_dialog_box_obj(std::pair<std::string, std::string> &text_map, CellPosition screen_pos) {
    DialogBox dialog;
    dialog.key = string_to_prompt(text_map.first);
    dialog.text = text_map.second;
    dialog.size = {4, static_cast<int>(dialog.text.length()) + 4};
    dialog.position_on_screen = screen_pos;
    init_dialog_buttons(dialog);
    return dialog;
}

void handle_dialog_draws(DialogManager &dialog_manager) {
    for(std::pair<const GameScreens, std::unordered_map<Prompt, DialogBox>> &dialog_map : dialog_manager.dialog_box){
        for (std::pair<const Prompt, DialogBox> &kv_pair : dialog_map.second) {
            if (kv_pair.second.open) {
                draw_dialog_panel(kv_pair.second);
            } else {
                ncplane_move_bottom(kv_pair.second.panel);
            }
        }
    }
}

void grow_garden_plants(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); ++i) {
        for (size_t j = 0; j < garden.plots[i].size(); ++j) {
            Plot &plot = garden.plots[i][j];
            if (plot.occupied) {
                grow_plant(plot.pot.plant);
            }
        }
    }
};

DialogManager init_dialog_manager(std::vector<std::string> const &dialog_filenames) {
    DialogManager dialog_manager;
    //Todo refactor this into its own open file function
    for (size_t i = 0; i < dialog_filenames.size(); i++) {
        try {
            dialog_manager.game_text.push_back(init_text_storage(dialog_filenames[i]));
        } catch (const std::runtime_error &e) {
            std::cerr << "Error encountered: " << e.what() << "current-file:" << dialog_filenames[i] << std::endl;
        }
    }

    for (size_t i = 0; i < dialog_manager.game_text.size(); i++) {
        for (auto &[screen_key, prompts] : dialog_manager.game_text[i].nested_text_map) {
            for (auto &[prompt_key, prompt_text] : prompts) {
                // Hardcoded position for now.
                //Todo resolve prompt key to enum and assign
                std::pair<std::string, std::string> text_map = {prompt_key, prompt_text};
                DialogBox dialog_box = init_dialog_box_obj(text_map, {10, 0});
                dialog_manager.dialog_box[screen_key][dialog_box.key] = dialog_box;
            }
        }
    }

    return dialog_manager;
}

ncplane* get_dialog_plane(UiManager &ui_manager, InteractionKeys interaction_keys){
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    ncplane *plane = nullptr; 
    GameScreens &parent_screen = ui_manager.open_screen; 
    Prompt &child_dialog_box = interaction_keys.dialog_interaction_value.child_dialog_box;

    auto dialog_map_iter = dialog_manager.dialog_box.find(parent_screen);

    if(dialog_map_iter != dialog_manager.dialog_box.end()){

        auto dialog_boxes_iter = dialog_map_iter -> second.find(child_dialog_box); //TODO this whole block can be pulled out into its own funcition check_dialog_planes()

        if(dialog_boxes_iter != dialog_map_iter -> second.end()){
            plane = dialog_boxes_iter -> second.panel;
        }
    }
    return plane;
}

ncplane* get_plane(InteractionKeys &interaction_keys, UiManager &ui_manager){
    ncplane *plane = nullptr; 

    switch(interaction_keys.interaction_type){

        case(InteractionType::garden_panel):{
            plane = ui_manager.garden_screen.garden.panel;
            break;
        }

        case(InteractionType::dialog_panel):{
            plane = get_dialog_plane(ui_manager, interaction_keys);
            break;
        }

        case(InteractionType::none):{
            plane = nullptr;
            break;
        }

    }


    return plane;
}

ClickedPlane get_clicked_plane(CellPosition const &clicked_pos, InteractionKeys &interaction_keys, UiManager &ui_manager){

    DialogManager &dialog_manager = ui_manager.dialog_manager;
    CellPosition clicked_pos_copy = clicked_pos;
    ClickedPlane clicked_plane;
    GameScreens &parent_screen = ui_manager.open_screen; 
    Prompt &child_dialog_box = interaction_keys.dialog_interaction_value.child_dialog_box;

    clicked_plane.plane = get_plane(interaction_keys,ui_manager);
    clicked_plane.interaction_keys = interaction_keys;
    // dont do this if interaction_key interaction type == plant
    if(interaction_keys.interaction_type == InteractionType::dialog_panel){
        if(translate_abs(clicked_plane.plane, clicked_pos_copy)){
        auto dialog_map_iter = dialog_manager.dialog_box.find(parent_screen);
            if(dialog_map_iter != dialog_manager.dialog_box.end()){
                auto dialog_boxes_iter = dialog_map_iter -> second.find(child_dialog_box);
                if(dialog_boxes_iter != dialog_map_iter -> second.end() && dialog_boxes_iter -> second.open){
                    clicked_plane.button_index = get_clicked_dialog_button_index(dialog_boxes_iter -> second, clicked_pos_copy); //init to -1 so assignment on function find failure is redundant.
                    clicked_plane.hit = true;
                }
            }
        }
    }
    if(interaction_keys.interaction_type == InteractionType::garden_panel){
        if(translate_abs(clicked_plane.plane, clicked_pos_copy)){
            clicked_plane.hit = true;
            clicked_plane.clicked_pos = clicked_pos_copy;
        }
    }
    
    return clicked_plane;
}

ClickedPlane* get_topmost_clicked_plane(std::vector<ClickedPlane> &clicked_planes){
    ClickedPlane *top_clicked = nullptr;

    for (ncplane *p = ncpile_top(clicked_planes.front().plane); p && !top_clicked; p = ncplane_below(p)) {
        for (ClickedPlane &cp : clicked_planes) {
            if (cp.plane == p) {
                top_clicked = &cp;
                break;
            }
        }
    }
    return top_clicked;

}

std::vector<DialogInteractionValues> build_interaction_values(DialogManager &dialog_manager, GameScreens &open_screen){
    DialogInteractionValues dialog_interaction_value; 
    std::vector<DialogInteractionValues> dialog_interaction_vector;
    dialog_interaction_value.parent_screen = open_screen;

    for(std::pair<const GameScreens, std::unordered_map<Prompt, DialogBox>> dialog_map : dialog_manager.dialog_box){
        auto &dialog_box = dialog_map.second;
        for(std::pair<const Prompt, DialogBox> dialog_kv_pair : dialog_box){
            dialog_interaction_value.child_dialog_box = dialog_kv_pair.first;
            dialog_interaction_vector.push_back(dialog_interaction_value);
        }
    }
    return dialog_interaction_vector;

}

std::vector<ClickedPlane> get_overlapping_clicked_planes(UiManager &ui_manager, CellPosition const &clicked_pos){
    InteractionKeys interaction_keys;
    std::vector<ClickedPlane> clicked_planes;
    ClickedPlane clicked_plane;
    std::vector<DialogInteractionValues> dialog_interaction_vector = build_interaction_values(ui_manager.dialog_manager,ui_manager.open_screen);
    
    interaction_keys.interaction_type = InteractionType::dialog_panel;

    for(DialogInteractionValues dialog_interaction_value : dialog_interaction_vector){

        interaction_keys.dialog_interaction_value = dialog_interaction_value;
        clicked_plane = get_clicked_plane(clicked_pos,interaction_keys,ui_manager);

        if(clicked_plane.hit){

            clicked_planes.push_back(clicked_plane);

        }
    }

    interaction_keys.interaction_type = InteractionType::garden_panel;

    clicked_plane = get_clicked_plane(clicked_pos, interaction_keys, ui_manager);

    if(clicked_plane.hit){
        clicked_planes.push_back(clicked_plane);
    }
    
    return clicked_planes;
}



ClickIntent build_click_intent(ClickedPlane *top_clicked, UiManager &ui_manager){
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    GameScreens &parent_screen = ui_manager.open_screen;
    ClickIntent click_intent;
    if(top_clicked){
        if (top_clicked->interaction_keys.interaction_type == InteractionType::dialog_panel) {
            if(top_clicked->button_index != -1){
                InteractionKeys &interaction_keys = top_clicked->interaction_keys;

                click_intent.key = interaction_keys.dialog_interaction_value.child_dialog_box;
                auto dialog_map_iter = dialog_manager.dialog_box.find(parent_screen);

                if (dialog_map_iter != dialog_manager.dialog_box.end()) {

                    auto dialog_boxes_iter = dialog_map_iter->second.find(interaction_keys.dialog_interaction_value.child_dialog_box);

                    if (dialog_boxes_iter != dialog_map_iter->second.end()) {

                        click_intent.target = &dialog_boxes_iter->second.buttons[top_clicked->button_index];
                        click_intent.interaction_type = interaction_keys.interaction_type;

                    }
                }
            }

        }

        if (top_clicked->interaction_keys.interaction_type == InteractionType::garden_panel){
            if(!check_if_any_plots_selected(ui_manager.garden_screen.garden)){
                ui_manager.garden_screen.pending_plot = top_clicked->clicked_pos;
            }


            InteractionKeys &interaction_keys = top_clicked->interaction_keys;

            click_intent.interaction_type = interaction_keys.interaction_type;

            Plot const &selected_plot = get_plot_at(ui_manager.garden_screen.garden, ui_manager.garden_screen.pending_plot);

            click_intent.target = &selected_plot.plot_button;
        }
    }
    

    return click_intent;
}

ClickIntent detect_ui_click_intention(CellPosition const &clicked_pos, UiManager &ui_manager) {
    ClickIntent click_intent;
    ClickedPlane *top_clicked;

    std::vector<ClickedPlane> clicked_planes = get_overlapping_clicked_planes(ui_manager, clicked_pos);
    if(ui_manager.open_screen == GameScreens::garden){
        if (!clicked_planes.empty()) {
            top_clicked = get_topmost_clicked_plane(clicked_planes);
            if(top_clicked){
                click_intent = build_click_intent(top_clicked,ui_manager);
            }
        }
    }

    return click_intent;
}

void handle_intended_click(const ClickIntent &intended_click){
    intended_click.target->on_click();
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

void register_dialog_boxes(ncplane *screen, DialogManager &dialog_manager){
    for (auto &[screen_key, dialog_boxes] : dialog_manager.dialog_box) {
        for (auto &[dialog_key, dialog] : dialog_boxes) {
            init_dialog_panel(screen, dialog);
        }
    }
}

void put_to_ui_manager(GardenScreen &garden_screen, UiManager &ui_manager){
    ui_manager.garden_screen = garden_screen;
    garden_screen.assigned_to_manager = true;
}
// void assign_and_ready_garden_screen(GardenScreen &garden_screen, UiManager &ui_manager){
//     Size &garden_plot_size = garden_screen.garden.garden_rect.garden_size;
//     CellPosition &garden_pos = garden_screen.garden.garden_rect.position;

//     garden_screen.garden = init_garden(garden_pos,garden_plot_size,ui_manager.main_screen);
//     put_to_ui_manager(garden_screen,ui_manager);
//     garden_screen.ready = true;
// }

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
