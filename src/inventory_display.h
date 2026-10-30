#pragma once

#include <ui_types.h>
#include <player.h>
#include <string>
#include <vector>

struct InventoryDisplayLayout{
    CellPosition starting_pos = {5,30};
    Rect button_rect = {.position = {starting_pos.y,starting_pos.x}, 
                        .size = {3,45}};
    int color_difference = 40;
    uint64_t selected_color = NCCHANNELS_INITIALIZER(255,255,255,0,200,0);
    uint64_t default_color = NCCHANNELS_INITIALIZER(255,255,255,0,100,0);
};

struct InventoryOption{
    UiInteractable button;
    ncplane *panel;
    std::string label;
    Rect rect;
    uint64_t background_color;
    // which flower in player.harvest_vector this row stands for
    size_t harvest_index;
    size_t flower_index;
};

struct InventoryDisplay {
    InventoryDisplayLayout layout;
    std::vector<InventoryOption> options;
    size_t selected_option = 0;
    bool has_selection = false; // false until a row is clicked, and again after the rows are rebuilt
};

uint64_t darken_background_green(uint64_t channels, int color_difference){
    unsigned red = 0;
    unsigned green = 0;
    unsigned blue = 0;
    ncchannels_bg_rgb8(channels, &red, &green, &blue);

    unsigned difference = static_cast<unsigned>(color_difference);
    if(green > difference){
        green -= difference;
    } else {
        green = 0;
    }
    ncchannels_set_bg_rgb8(&channels, red, green, blue);
    return channels;
}

uint64_t lighten_background_red(uint64_t channels, int color_difference){
    unsigned red = 0;
    unsigned green = 0;
    unsigned blue = 0;
    ncchannels_bg_rgb8(channels, &red, &green, &blue);

    unsigned difference = static_cast<unsigned>(color_difference);

    if(red > difference){
        red += difference;
    } else {
        red = 0;
    }
    ncchannels_set_bg_rgb8(&channels, red, green, blue);
    return channels;
}

uint64_t pick_inventory_row_color(const InventoryDisplayLayout &layout, size_t row_index){
    bool is_odd_row = row_index % 2 == 1;
    if(is_odd_row){
        return darken_background_green(layout.default_color, layout.color_difference);
    }
    return layout.default_color;
}

std::string build_inventory_label(const Harvest &harvest, const Flower &flower){
    float total_grams = flower.size * static_cast<float>(flower.quantity);
    return harvest.genetics.name + " | tier " + std::to_string(flower.tier) + " | " + float_to_string(total_grams) + "g";
}

void select_inventory_option(InventoryDisplay &inventory_display, size_t option_index){
    inventory_display.selected_option = option_index;
    inventory_display.has_selection = true;
}

// One row per flower in each harvest, in harvest_vector order. The planes aren't made here.
std::vector<InventoryOption> build_inventory_options(InventoryDisplay &inventory_display, const Player &player){
    std::vector<InventoryOption> options;
    const InventoryDisplayLayout &layout = inventory_display.layout;

    for(size_t harvest_index = 0; harvest_index < player.harvest_vector.size(); harvest_index++){
        const Harvest &harvest = player.harvest_vector[harvest_index];

        for(size_t flower_index = 0; flower_index < harvest.flowers.size(); flower_index++){
            size_t row_index = options.size();

            InventoryOption option;
            option.panel = nullptr;
            option.harvest_index = harvest_index;
            option.flower_index = flower_index;
            option.label = build_inventory_label(harvest, harvest.flowers[flower_index]);
            option.background_color = pick_inventory_row_color(layout, row_index);

            option.rect = layout.button_rect;
            option.rect.position.y += static_cast<int>(row_index) * layout.button_rect.size.rows;

            option.button.hitbox = {{0, 0}, option.rect.size}; // the row fills its whole plane
            option.button.label = option.label;
            option.button.enabled = true;
            // row_index is copied into the lambda, so each row remembers which one it is
            option.button.on_click = [&inventory_display, row_index](){select_inventory_option(inventory_display, row_index);};

            options.push_back(option);
        }
    }
    return options;
}

bool inventory_rows_match(const std::vector<InventoryOption> &current, const std::vector<InventoryOption> &fresh){
    if(current.size() != fresh.size()){
        return false;
    }
    for(size_t i = 0; i < current.size(); i++){
        bool same_flower = current[i].harvest_index == fresh[i].harvest_index && current[i].flower_index == fresh[i].flower_index;
        if(!same_flower || current[i].label != fresh[i].label){
            return false;
        }
    }
    return true;
}

void destroy_inventory_planes(InventoryDisplay &inventory_display){
    for(InventoryOption &option : inventory_display.options){
        ncplane_destroy(option.panel);
        option.panel = nullptr;
    }
}

// Call every tick while the shop is open. Only rebuilds when the player's harvests no longer
// match the rows on screen, and then clears the selection: the old index could now point at
// a different flower, or past the end.
void refresh_inventory_display(InventoryDisplay &inventory_display, const Player &player, ncplane *screen){
    std::vector<InventoryOption> fresh_options = build_inventory_options(inventory_display, player);
    if(inventory_rows_match(inventory_display.options, fresh_options)){
        return;
    }

    destroy_inventory_planes(inventory_display);
    for(InventoryOption &option : fresh_options){
        Rect &rect = option.rect;
        struct ncplane_options options = build_ncplane_options(rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, "Inventory Row");
        option.panel = ncplane_create(screen, &options);
    }
    inventory_display.options = fresh_options;
    inventory_display.has_selection = false;
}

void draw_inventory_display(InventoryDisplay &inventory_display){
    for(size_t i = 0; i < inventory_display.options.size(); i++){
        InventoryOption &option = inventory_display.options[i];
        bool is_selected = inventory_display.has_selection && inventory_display.selected_option == i;
        uint64_t color = option.background_color;
        if(is_selected){
            color = inventory_display.layout.selected_color;
        }
        ncplane_set_base(option.panel, " ", 0, color);
        // also give the text itself the row's colors, or it sits on the default background
        ncplane_set_channels(option.panel, color);
        int label_y = calculate_centered_x(option.rect.size.rows, 1);
        int label_x = calculate_centered_x(option.rect.size.cols, static_cast<int>(option.label.length()));
        ncplane_putstr_yx(option.panel, label_y, label_x, option.label.c_str());
    }
}
