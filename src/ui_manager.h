#pragma once

#include <garden.h>
#include <dialog.h>
#include <player.h>
#include <ui_types.h>

struct UiManager{
    GardenScreen garden_screen;
    DialogManager dialog_manager;
    GameScreens open_screen;
    PositionManager position_manager;
    
    ncplane *main_screen;
    notcurses *terminal;
    CellPosition clicked_pos;
    bool screens_ready;
};

PositionManager init_empty_position_manager(){
    PositionManager manager; 
    int gamescreen_sentenel = static_cast<int>(GameScreens::none);
    for(int i = 0; i < gamescreen_sentenel; i++){
        manager.panel_pos_map.try_emplace(static_cast<GameScreens>(i));
    }
    return manager;
}
void register_panel_to_position_manager(PositionManager &position_manager, PanelPositionData &panel_position_data){
    std::pair<PanelName, UiPanel> panel_pair;
    panel_pair.first = panel_position_data.panel_name;
    panel_pair.second = panel_position_data.panel_data;

    auto iter = position_manager.panel_pos_map.find(panel_position_data.game_screen);
    if(iter != position_manager.panel_pos_map.end()){
        iter -> second.insert(panel_pair);
    }
}
bool panel_passes_lookup_with_data(PositionManager &position_manager, PanelPositionData &panel_position_data){
    auto panel_iter = position_manager.panel_pos_map.find(panel_position_data.game_screen);
    if(panel_iter != position_manager.panel_pos_map.end()){
        auto rect_iter = panel_iter ->second.find(panel_position_data.panel_name);
        if(rect_iter != panel_iter -> second.end()){
            return true;
        }
    }    
    return false;
}
Rect& get_rect_from_position_manager(PositionManager &position_manager, PanelPositionData &panel_position_data){ 
    if(panel_passes_lookup_with_data(position_manager, panel_position_data)){
        return position_manager.panel_pos_map.at(panel_position_data.game_screen).at(panel_position_data.panel_name).rect;
    }
    throw std::runtime_error("unable to get rect with the provided panel data");
}  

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

void handle_plot_button_click(UiManager &ui_manager){
    Garden &garden = ui_manager.garden_screen.garden;
    DialogManager &dialog_manager = ui_manager.dialog_manager;
    // Already translated to garden-panel coordinates by the hit-test in build_click_intent.
    CellPosition &pending_plot = ui_manager.garden_screen.pending_plot;

    if ( !check_if_any_plots_selected(garden)){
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

void init_garden(UiManager &ui_manager, ncplane *screen){
    Rect &garden_rect = ui_manager.garden_screen.garden.garden_rect;
    Size &garden_size = garden_rect.size;
    Garden garden;
    fill_garden_with_plots(garden_size.rows, garden_size.cols,garden);
    garden.garden_rect = garden_rect;
    init_garden_panel(screen,garden);
    ui_manager.garden_screen.garden = garden;
    init_garden_interactables(ui_manager);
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
