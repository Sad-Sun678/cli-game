#pragma once

#include <ui_types.h>
#include <plants.h>

struct Plot {
    CellPosition position;
    Pot pot;
    int index;
    bool occupied;
    bool selected;
    UiInteractable plot_button;
};
struct GardenLayout{
    Rect garden_rect = {
        .position = {3, 20},
        .size = {10, 20}
    };
};
struct Garden {
    std::vector<std::vector<Plot>> plots;
    ncplane *panel;
    // Seed active_seed; maybe do something like this later so that the garden knows what seed to plant
    GardenLayout layout;
    size_t active_seed_index;
    
};

struct SeedOption{
    Seed seed;
    size_t player_pouch_index;
    bool is_selected = false;
    Rect rect;
    UiInteractable button;
    ncplane *panel;
    size_t menu_index;
};

struct SeedPouchSelectorMenuLayout{
    CellPosition start_position = {3, 60};
    Size seed_button_size = {5,15};
    uint64_t background_color = NCCHANNELS_INITIALIZER(255,255,255,176,129,2);
    uint64_t selected_color = NCCHANNELS_INITIALIZER(255,255,255,252,186,3);
};
struct SeedPouchSelectorMenu{
    std::vector<SeedOption> plantable_seeds;
    SeedPouchSelectorMenuLayout layout;
};

struct GardenScreen{
    ncplane *root; // full-terminal parent of every garden plane; moved off-screen to hide the screen
    Garden garden;
    GameScreens key = GameScreens::garden;
    SeedPouchSelectorMenu seeds_menu;
    CellPosition pending_plot;
};


const char *icon_for_lifecycle(Lifecycle lifecycle) {
    switch (lifecycle) {
    case Lifecycle::seedling:
        return "S";
    case Lifecycle::vegitative:
        return "V";
    case Lifecycle::preflower:
        return "P";
    case Lifecycle::flowering:
        return "F";
    case Lifecycle::harvest:
        return "H";
    case Lifecycle::harvested:
        return "#";
    }
    
    return "?";
}

void draw_plant_icons(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            const Plot &plot = garden.plots[i][j];
            int row = static_cast<int>(i);
            int col = static_cast<int>(j);

            const char *farm_plot_icon = ".";
            if (plot.occupied) {
                farm_plot_icon = icon_for_lifecycle(plot.pot.plant.lifecycle);
            }
            ncplane_putstr_yx(garden.panel, row, col, farm_plot_icon);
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

void draw_x_at_selected_plot(Garden &garden){
    for (size_t i = 0; i < garden.plots.size(); i++) {
        for (size_t j = 0; j < garden.plots[i].size(); j++) {
            auto &plot = garden.plots[i][j];

            if (plot.selected) {
                ncplane_putstr_yx(garden.panel, static_cast<int>(i), static_cast<int>(j), "X");
            }
        }
    }
}

void draw_garden_panel(Garden &garden) {
    ncplane_erase(garden.panel);
    u_int64_t panel_color = static_cast<uint64_t>(BackgroundColor::green);
    ncplane_set_base(garden.panel, ".", 0, panel_color);
    draw_plant_icons(garden);
    draw_x_at_selected_plot(garden);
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

void deselect_plot(Garden &garden, CellPosition selected_plot) {
    garden.plots[selected_plot.y][selected_plot.x].selected = false;
}

void init_garden_panel(ncplane *screen, Garden &garden) {
    int rows = static_cast<int>(garden.plots.size());
    int cols = rows > 0 ? static_cast<int>(garden.plots[0].size()) : 0;
    struct ncplane_options garden_plane_opts = build_ncplane_options(garden.layout.garden_rect.position.y, garden.layout.garden_rect.position.x, rows, cols, "garden");
    ncplane *garden_plane = ncplane_create(screen, &garden_plane_opts);
    garden.panel = garden_plane;
}

void grow_plant_if_occupied(Plot &plot){
    if (plot.occupied && plot.pot.plant.lifecycle != Lifecycle::harvested) {
        grow_plant(plot.pot.plant);
    }
}

void grow_garden_plants(Garden &garden) {
    for (size_t i = 0; i < garden.plots.size(); ++i) {
        for (size_t j = 0; j < garden.plots[i].size(); ++j) {
            grow_plant_if_occupied(garden.plots[i][j]);
        }
    }
};

void assign_data_to_plot(Plot &plot, Plant &plant, GrowthConditions &growth_conditions){
    plot.pot.plant = plant;
    // put soil in pot set true
    growth_conditions.soil_comp.in_pot = true;    
    plot.pot.conditions = growth_conditions;
}

Harvest harvest_plot(Plot &plot){
    Plant &plant = plot.pot.plant;
    Harvest harvest;
    harvest = harvest_plant(plant);
    plot.pot.conditions.soil_comp.in_pot = false;
    
    return harvest;
}
bool is_plot_harvested(Plot &plot){
    if(plot.pot.plant.lifecycle == Lifecycle::harvested){
        return true;
    }
    return false;
}
bool is_plot_harvestable (const Plot &plot){
   const Plant &plant = plot.pot.plant;
    if(plant.lifecycle == Lifecycle::harvest){
        if(plot.occupied && plot.pot.conditions.soil_comp.in_pot){
            return true;            
        }
    }
    return false;
}

SeedOption build_seed_option(Seed &seed, size_t &player_pouch_index, Rect &rect, UiInteractable &button, size_t &menu_index){
    SeedOption seed_option;
    seed_option.seed = seed;
    seed_option.player_pouch_index = player_pouch_index;
    seed_option.rect = rect;
    seed_option.button = button;
    seed_option.menu_index = menu_index;
    return seed_option;
}
void init_seed_option_base(Seed &seed, Rect &rect, size_t &index, SeedOption &option){
    option.rect = rect;
    option.menu_index = index;
    option.player_pouch_index = index;
    option.seed = seed;
}
void set_active_seed_index(Garden &garden, size_t &index){
    garden.active_seed_index = index;
}
void init_option_on_click(SeedOption &option, Garden &garden){
    option.button.on_click = [&garden, &option](){set_active_seed_index(garden ,option.player_pouch_index);};
}
UiInteractable build_seed_option_button(SeedOption &seed_option, Garden &garden, size_t &index){
    UiInteractable button;
    button.enabled = true;
    button.hitbox = {{0, 0}, seed_option.rect.size}; // the button fills its whole plane
    button.label = seed_option.seed.name;
    // index is copied into the lambda, so it stays valid after the caller's loop ends
    button.on_click = [&garden, index](){garden.active_seed_index = index;};
    return button;
}

void init_option_plane(SeedOption &option, ncplane *screen, int &index){
    std::string plane_id = "seed_option_" + std::to_string(index);
    struct ncplane_options plane_opts = build_ncplane_options(option.rect.position.y, option.rect.position.x, option.rect.size.rows, option.rect.size.cols, plane_id.c_str());
    option.panel = ncplane_create(screen,&plane_opts);
}



void init_base_seed_options(Player &player, ncplane *screen, Garden &garden, SeedPouchSelectorMenu &menu){
    int y_offset = 0;
    for(size_t i = 0; i < player.seed_pouch.size(); i++){
        SeedOption option;
        int index = static_cast<int>(i);
        Rect rect = {
            .position{
                .y = menu.layout.start_position.y + y_offset,
                .x = menu.layout.start_position.x
            },
            .size = menu.layout.seed_button_size
        };

        init_seed_option_base(player.seed_pouch[i],rect,i,option);
        init_option_plane(option, screen, index);
        option.button = build_seed_option_button(option, garden, i);

        // pushed last, so the copy in the vector carries the finished plane and button
        menu.plantable_seeds.push_back(option);

        y_offset += menu.layout.seed_button_size.rows;

    };
    
}

SeedPouchSelectorMenu build_seed_selector_menu(Player &player, Garden &garden, ncplane *screen){
    SeedPouchSelectorMenu menu;
    if(player.seed_pouch.size() >= 1){
        init_base_seed_options(player, screen, garden, menu);
    }
    return menu;

}

