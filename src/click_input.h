#pragma once

#include <ui_manager.h>
#include <ctime>

struct GardenInteractionValues{
    GameScreens parent_screen;
    Prompt child_box;
};
struct DialogInteractionValues{
    GameScreens parent_screen;
    Prompt child_dialog_box;
};
struct NavInteractionValues{
    NavId nav_id;
};
struct InteractionKeys{
    DialogInteractionValues dialog_interaction_value;
    GardenInteractionValues garden_interaction_value;
    NavInteractionValues nav_interaction_value;
    InteractionType interaction_type;
};

struct HitTestResult {
    ncplane *plane;
    InteractionKeys interaction_keys;
    int button_index;
    bool hit = false;
    CellPosition clicked_pos;
};

struct ClickIntent {
    Prompt key;
    const UiInteractable *target = nullptr;
    InteractionType interaction_type = InteractionType::none;
};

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
        case(InteractionType::nav_panel):{
            auto nav_option = ui_manager.nav_cluster.nav_planes.find(interaction_keys.nav_interaction_value.nav_id);
            if(nav_option != ui_manager.nav_cluster.nav_planes.end()){
                plane = nav_option -> second.plane;
            }
            break;
        }
        case(InteractionType::none):{
            plane = nullptr;
            break;
        }
    }
    return plane;
}

void mark_button_index_if_hit(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy, HitTestResult &hit_result){
    //Todo cut down signature somehow 

    DialogManager &dialog_manager = ui_manager.dialog_manager;
    GameScreens &parent_screen = ui_manager.open_screen;
    Prompt &child_dialog_box = interaction_keys.dialog_interaction_value.child_dialog_box;

    auto dialog_map_iter = dialog_manager.dialog_box.find(parent_screen);
    if(dialog_map_iter != dialog_manager.dialog_box.end()){
        auto dialog_boxes_iter = dialog_map_iter -> second.find(child_dialog_box);
        if(dialog_boxes_iter != dialog_map_iter -> second.end() && dialog_boxes_iter -> second.open){
            if(translate_abs(get_plane(interaction_keys,ui_manager), clicked_pos_copy)){
                hit_result.button_index = get_clicked_dialog_button_index(dialog_boxes_iter -> second, clicked_pos_copy); 
                hit_result.hit = true;
            }
        }
    }
}

void mark_clicked_pos_if_hit(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy, HitTestResult &hit_result){
    //TODO cut down this sig too 
    if(translate_abs(get_plane(interaction_keys,ui_manager), clicked_pos_copy)){
        hit_result.hit = true;
        hit_result.clicked_pos = clicked_pos_copy;
    }    
}

HitTestResult find_clicked_dialog_button(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy){
    HitTestResult hit_result;
    hit_result.plane = get_plane(interaction_keys,ui_manager);
    hit_result.interaction_keys = interaction_keys;
    mark_button_index_if_hit(ui_manager, interaction_keys, clicked_pos_copy, hit_result);
    return hit_result;
}

HitTestResult find_clicked_cell(UiManager &ui_manager ,InteractionKeys &interaction_keys ,CellPosition &clicked_pos_copy){
    HitTestResult hit_result;
    hit_result.plane = get_plane(interaction_keys,ui_manager);
    hit_result.interaction_keys = interaction_keys;
    mark_clicked_pos_if_hit(ui_manager,interaction_keys,clicked_pos_copy,hit_result);
    return hit_result;
}

HitTestResult hit_test_plane(CellPosition const &clicked_pos, InteractionKeys &interaction_keys, UiManager &ui_manager){

    CellPosition clicked_pos_copy = clicked_pos;
    HitTestResult hit_result;

    switch(interaction_keys.interaction_type){
        case(InteractionType::dialog_panel):{
            hit_result = find_clicked_dialog_button(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::garden_panel):{
            hit_result = find_clicked_cell(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::nav_panel):{
            hit_result = find_clicked_cell(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::none):{
            hit_result.plane = get_plane(interaction_keys, ui_manager);
            break;
        }
    }
    return hit_result;
    
}

HitTestResult* pick_topmost_hit(std::vector<HitTestResult> &hits){
    HitTestResult *topmost_hit = nullptr;

    for (ncplane *p = ncpile_top(hits.front().plane); p && !topmost_hit; p = ncplane_below(p)) {
        for (HitTestResult &candidate : hits) {
            if (candidate.plane == p) {
                topmost_hit = &candidate;
                break;
            }
        }
    }
    return topmost_hit;
}

std::vector<DialogInteractionValues> build_dialog_interaction_values(DialogManager &dialog_manager, GameScreens &open_screen){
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

InteractionKeys build_dialog_interaction_keys(InteractionType &interaction_type, DialogInteractionValues &dialog_interaction_value){
    InteractionKeys interaction_keys;
    interaction_keys.dialog_interaction_value = dialog_interaction_value;
    interaction_keys.interaction_type = interaction_type;
    return interaction_keys;
}

InteractionKeys build_nav_interaction_keys(InteractionType &interaction_type, NavInteractionValues &nav_interaction_value){
    InteractionKeys interaction_keys;
    interaction_keys.nav_interaction_value = nav_interaction_value;
    interaction_keys.interaction_type = interaction_type;
    return interaction_keys;
}

InteractionKeys build_garden_interaction_keys(InteractionType &interaction_type, GardenInteractionValues &garden_interaction_value){
    InteractionKeys interaction_keys;
    interaction_keys.garden_interaction_value = garden_interaction_value;
    interaction_keys.interaction_type = interaction_type;
    return interaction_keys;
}

void push_dialog_hits(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<HitTestResult> *hits){
    InteractionType interaction_type;
    InteractionKeys interaction_keys;
    HitTestResult hit_result;

    std::vector<DialogInteractionValues> dialog_interaction_vector = build_dialog_interaction_values(ui_manager.dialog_manager,ui_manager.open_screen);

    for(DialogInteractionValues dialog_interaction_value : dialog_interaction_vector){
        interaction_type = InteractionType::dialog_panel;
        interaction_keys = build_dialog_interaction_keys(interaction_type,dialog_interaction_value);
        hit_result = hit_test_plane(clicked_pos,interaction_keys,ui_manager);

        if(hit_result.hit){

            hits -> push_back(hit_result);

        }
    }
}

void push_garden_hits(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<HitTestResult> *hits){
    HitTestResult hit_result;
    InteractionType interaction_type = InteractionType::garden_panel;
    InteractionKeys interaction_keys;
    GameScreens &open_screen = ui_manager.open_screen;
    GardenInteractionValues garden_interaction_values;
    garden_interaction_values.parent_screen = open_screen;
    garden_interaction_values.child_box = Prompt::none;
    interaction_keys = build_garden_interaction_keys(interaction_type, garden_interaction_values);


    hit_result = hit_test_plane(clicked_pos, interaction_keys, ui_manager);

    if(hit_result.hit){
        hits ->push_back(hit_result);
    }
}

void push_nav_hits(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<HitTestResult> *hits){
    InteractionType interaction_type = InteractionType::nav_panel;
    for(const auto& nav_plane : ui_manager.nav_cluster.nav_planes){
        NavInteractionValues interaction_values; 
        interaction_values.nav_id = nav_plane.first;
        InteractionKeys interaction_keys = build_nav_interaction_keys(interaction_type, interaction_values);
        HitTestResult hit_result = hit_test_plane(clicked_pos,interaction_keys, ui_manager);
        if(hit_result.hit){
            hits -> push_back(hit_result);
        }
    }
}

std::vector<HitTestResult> collect_hits(UiManager &ui_manager, CellPosition const &clicked_pos){
    std::vector<HitTestResult> hits;

    push_dialog_hits(ui_manager,clicked_pos,&hits);
    push_nav_hits(ui_manager,clicked_pos,&hits);

    switch(ui_manager.open_screen){
        case(GameScreens::garden):{
            push_garden_hits(ui_manager,clicked_pos,&hits);
            break;
        }
        case(GameScreens::shop):{
            break;
        }
        case(GameScreens::none):{
            //do no thing 
            break;
        }
    }
    
    return hits;
}

ClickIntent build_dialog_panel_click_intent(HitTestResult *topmost_hit, UiManager &ui_manager){
    ClickIntent click_intent;
    if(topmost_hit->button_index != -1){
        InteractionKeys &interaction_keys = topmost_hit->interaction_keys;
        click_intent.key = interaction_keys.dialog_interaction_value.child_dialog_box;
        auto dialog_map_iter = ui_manager.dialog_manager.dialog_box.find(ui_manager.open_screen);
        if (dialog_map_iter != ui_manager.dialog_manager.dialog_box.end()) {
            auto dialog_boxes_iter = dialog_map_iter->second.find(interaction_keys.dialog_interaction_value.child_dialog_box);
            if (dialog_boxes_iter != dialog_map_iter->second.end()) {
                click_intent.target = &dialog_boxes_iter->second.buttons[topmost_hit->button_index];
                click_intent.interaction_type = interaction_keys.interaction_type;
            }
        }
    }   
    return click_intent;
}

ClickIntent build_garden_panel_click_intent(HitTestResult *topmost_hit, UiManager &ui_manager){
    ClickIntent click_intent;
    InteractionKeys &interaction_keys = topmost_hit->interaction_keys;


    if(!check_if_any_plots_selected(ui_manager.garden_screen.garden)){
        ui_manager.garden_screen.pending_plot = topmost_hit->clicked_pos;
    }


    Plot const &selected_plot = get_plot_at(ui_manager.garden_screen.garden, ui_manager.garden_screen.pending_plot);

    click_intent.interaction_type = interaction_keys.interaction_type;
    click_intent.target = &selected_plot.plot_button;

    return click_intent;
}

ClickIntent build_click_intent(HitTestResult *topmost_hit, UiManager &ui_manager){

    ClickIntent click_intent;
    if(topmost_hit){
        switch(topmost_hit->interaction_keys.interaction_type){
            case(InteractionType::dialog_panel):{
                click_intent = build_dialog_panel_click_intent(topmost_hit,ui_manager);
                break;
            }
            case(InteractionType::garden_panel):{
                click_intent = build_garden_panel_click_intent(topmost_hit,ui_manager);
                break;
            }
            case(InteractionType::nav_panel):{
                NavId nav_id = topmost_hit->interaction_keys.nav_interaction_value.nav_id;
                const auto& nav_option_ptr = ui_manager.nav_cluster.nav_planes.find(nav_id);
                if(nav_option_ptr != ui_manager.nav_cluster.nav_planes.end()){
                    click_intent.target = &nav_option_ptr -> second.button; 
                    click_intent.interaction_type = InteractionType::nav_panel;
                }
                break;
            }
            case(InteractionType::none):{
                break;
            }
        }
    }
    
    return click_intent;
}

ClickIntent detect_ui_click_intention(CellPosition const &clicked_pos, UiManager &ui_manager) {
    ClickIntent click_intent;
    HitTestResult *topmost_hit;

    std::vector<HitTestResult> hits = collect_hits(ui_manager, clicked_pos);
    
    if (!hits.empty()) {
        topmost_hit = pick_topmost_hit(hits);
        if(topmost_hit){
            click_intent = build_click_intent(topmost_hit,ui_manager);
        }
    }

    return click_intent;
}

void handle_intended_click(const ClickIntent &intended_click){
    intended_click.target->on_click();
}
