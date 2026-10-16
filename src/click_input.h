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

struct ClickedPlane {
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

void mark_button_index_if_hit(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy, ClickedPlane &clicked_plane){
    //Todo cut down signature somehow 

    DialogManager &dialog_manager = ui_manager.dialog_manager;
    GameScreens &parent_screen = ui_manager.open_screen;
    Prompt &child_dialog_box = interaction_keys.dialog_interaction_value.child_dialog_box;

    auto dialog_map_iter = dialog_manager.dialog_box.find(parent_screen);
    if(dialog_map_iter != dialog_manager.dialog_box.end()){
        auto dialog_boxes_iter = dialog_map_iter -> second.find(child_dialog_box);
        if(dialog_boxes_iter != dialog_map_iter -> second.end() && dialog_boxes_iter -> second.open){
            if(translate_abs(get_plane(interaction_keys,ui_manager), clicked_pos_copy)){
                clicked_plane.button_index = get_clicked_dialog_button_index(dialog_boxes_iter -> second, clicked_pos_copy); 
                clicked_plane.hit = true;
            }
        }
    }
}

void mark_clicked_pos_if_hit(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy, ClickedPlane &clicked_plane){
    //TODO cut down this sig too 
    if(translate_abs(get_plane(interaction_keys,ui_manager), clicked_pos_copy)){
        clicked_plane.hit = true;
        clicked_plane.clicked_pos = clicked_pos_copy;
    }    
}

ClickedPlane resolve_dialog_clicked_plane(UiManager &ui_manager, InteractionKeys &interaction_keys, CellPosition &clicked_pos_copy){
    ClickedPlane clicked_plane;
    clicked_plane.plane = get_plane(interaction_keys,ui_manager);
    clicked_plane.interaction_keys = interaction_keys;
    mark_button_index_if_hit(ui_manager, interaction_keys, clicked_pos_copy, clicked_plane);
    return clicked_plane;
}

ClickedPlane make_clicked_plane(UiManager &ui_manager ,InteractionKeys &interaction_keys ,CellPosition &clicked_pos_copy){
    ClickedPlane clicked_plane;
    clicked_plane.plane = get_plane(interaction_keys,ui_manager);
    clicked_plane.interaction_keys = interaction_keys;
    mark_clicked_pos_if_hit(ui_manager,interaction_keys,clicked_pos_copy,clicked_plane);
    return clicked_plane;
}

ClickedPlane get_clicked_plane(CellPosition const &clicked_pos, InteractionKeys &interaction_keys, UiManager &ui_manager){

    CellPosition clicked_pos_copy = clicked_pos;
    ClickedPlane clicked_plane;

    switch(interaction_keys.interaction_type){
        case(InteractionType::dialog_panel):{
            clicked_plane = resolve_dialog_clicked_plane(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::garden_panel):{
            clicked_plane = make_clicked_plane(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::nav_panel):{
            clicked_plane = make_clicked_plane(ui_manager,interaction_keys,clicked_pos_copy);
            break;
        }
        case(InteractionType::none):{
            clicked_plane.plane = get_plane(interaction_keys, ui_manager);
            break;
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

void push_dialog_interaction_on_hit(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<ClickedPlane> *clicked_planes){
    InteractionType interaction_type;
    InteractionKeys interaction_keys;
    ClickedPlane clicked_plane;

    std::vector<DialogInteractionValues> dialog_interaction_vector = build_interaction_values(ui_manager.dialog_manager,ui_manager.open_screen);

    for(DialogInteractionValues dialog_interaction_value : dialog_interaction_vector){
        interaction_type = InteractionType::dialog_panel;
        interaction_keys = build_dialog_interaction_keys(interaction_type,dialog_interaction_value);
        clicked_plane = get_clicked_plane(clicked_pos,interaction_keys,ui_manager);

        if(clicked_plane.hit){

            clicked_planes -> push_back(clicked_plane);

        }
    }
}

void push_garden_interaction_on_hit(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<ClickedPlane> *clicked_planes){
    ClickedPlane clicked_plane;
    InteractionType interaction_type = InteractionType::garden_panel;
    InteractionKeys interaction_keys;
    GameScreens &open_screen = ui_manager.open_screen;
    GardenInteractionValues garden_interaction_values;
    garden_interaction_values.parent_screen = open_screen;
    garden_interaction_values.child_box = Prompt::none;
    interaction_keys = build_garden_interaction_keys(interaction_type, garden_interaction_values);


    clicked_plane = get_clicked_plane(clicked_pos, interaction_keys, ui_manager);

    if(clicked_plane.hit){
        clicked_planes ->push_back(clicked_plane);
    }
}

void push_nav_action_on_hit(UiManager &ui_manager, CellPosition const &clicked_pos, std::vector<ClickedPlane> *clicked_planes){
    InteractionType interaction_type = InteractionType::nav_panel;
    for(const auto& nav_plane : ui_manager.nav_cluster.nav_planes){
        NavInteractionValues interaction_values; 
        interaction_values.nav_id = nav_plane.first;
        InteractionKeys interaction_keys = build_nav_interaction_keys(interaction_type, interaction_values);
        ClickedPlane clicked_plane = get_clicked_plane(clicked_pos,interaction_keys, ui_manager);
        if(clicked_plane.hit){
            clicked_planes -> push_back(clicked_plane);
        }
    }
}

std::vector<ClickedPlane> get_overlapping_clicked_planes(UiManager &ui_manager, CellPosition const &clicked_pos){
    std::vector<ClickedPlane> clicked_planes;

    push_dialog_interaction_on_hit(ui_manager,clicked_pos,&clicked_planes);
    push_nav_action_on_hit(ui_manager,clicked_pos,&clicked_planes);

    switch(ui_manager.open_screen){
        case(GameScreens::garden):{
            push_garden_interaction_on_hit(ui_manager,clicked_pos,&clicked_planes);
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
    
    return clicked_planes;
}

ClickIntent build_dialog_panel_click_intent(ClickedPlane *top_clicked, UiManager &ui_manager){
    ClickIntent click_intent;
    if(top_clicked->button_index != -1){
        InteractionKeys &interaction_keys = top_clicked->interaction_keys;
        click_intent.key = interaction_keys.dialog_interaction_value.child_dialog_box;
        auto dialog_map_iter = ui_manager.dialog_manager.dialog_box.find(ui_manager.open_screen);
        if (dialog_map_iter != ui_manager.dialog_manager.dialog_box.end()) {
            auto dialog_boxes_iter = dialog_map_iter->second.find(interaction_keys.dialog_interaction_value.child_dialog_box);
            if (dialog_boxes_iter != dialog_map_iter->second.end()) {
                click_intent.target = &dialog_boxes_iter->second.buttons[top_clicked->button_index];
                click_intent.interaction_type = interaction_keys.interaction_type;
            }
        }
    }   
    return click_intent;
}

ClickIntent build_garden_panel_click_intent(ClickedPlane *top_clicked, UiManager &ui_manager){
    ClickIntent click_intent;
    InteractionKeys &interaction_keys = top_clicked->interaction_keys;


    if(!check_if_any_plots_selected(ui_manager.garden_screen.garden)){
        ui_manager.garden_screen.pending_plot = top_clicked->clicked_pos;
    }


    Plot const &selected_plot = get_plot_at(ui_manager.garden_screen.garden, ui_manager.garden_screen.pending_plot);

    click_intent.interaction_type = interaction_keys.interaction_type;
    click_intent.target = &selected_plot.plot_button;

    return click_intent;
}

ClickIntent build_click_intent(ClickedPlane *top_clicked, UiManager &ui_manager){

    ClickIntent click_intent;
    if(top_clicked){
        switch(top_clicked->interaction_keys.interaction_type){
            case(InteractionType::dialog_panel):{
                click_intent = build_dialog_panel_click_intent(top_clicked,ui_manager);
                break;
            }
            case(InteractionType::garden_panel):{
                click_intent = build_garden_panel_click_intent(top_clicked,ui_manager);
                break;
            }
            case(InteractionType::nav_panel):{
                NavId nav_id = top_clicked->interaction_keys.nav_interaction_value.nav_id;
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
    ClickedPlane *top_clicked;

    std::vector<ClickedPlane> clicked_planes = get_overlapping_clicked_planes(ui_manager, clicked_pos);
    
    if (!clicked_planes.empty()) {
        top_clicked = get_topmost_clicked_plane(clicked_planes);
        if(top_clicked){
            click_intent = build_click_intent(top_clicked,ui_manager);
        }
    }

    return click_intent;
}

void handle_intended_click(const ClickIntent &intended_click){
    intended_click.target->on_click();
}
