#pragma once

#include <ui_types.h>
#include <plants.h>
#include <string>
#include <unordered_map>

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

std::string return_string_from_enum_index(int enum_index){
    //Todo replace hacked in error handling
    switch(static_cast<NavId>(enum_index)){
        case NavId::shop : return "Shop"; break; 
        case NavId::garden : return "Garden"; break;
        case NavId::none : return "Error"; break;
    }
    return "Error";
}

ncplane* init_nav_option_plane(ncplane *screen, Rect &rect,std::string &button_label){
    
    struct ncplane_options player_plane_opts = build_ncplane_options(rect.position.y, rect.position.x, rect.size.rows, rect.size.cols,button_label.c_str()); // 0, 20 , 1 , 6 first position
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
