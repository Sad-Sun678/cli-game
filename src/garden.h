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

const char *icon_for_lifecycle(Lifecycle lifecycle) {
    //Todo Change name to get lifecycle icon or something like that 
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
    }
    
    return "?";
}

void draw_plant_icons( Garden &garden ) {
    
    for ( size_t i = 0; i < garden.plots.size(); i++ ) {

        for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

            const Plot &plot = garden.plots[i][j];
            const char *farm_plot_icon = ".";

            if( plot.occupied ){

                if ( plot.pot.plant.has_value() ) {

                    farm_plot_icon = icon_for_lifecycle( plot.pot.plant.value().lifecycle );

                } else {
                    
                    farm_plot_icon = "U"; // U looks like an empty pot kinda

                }

            }

            int row = static_cast<int>( i );
            int col = static_cast<int>( j );

            ncplane_putstr_yx( garden.panel, row, col, farm_plot_icon );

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

void grow_plant_if_occupied( Plot &plot ) {

    if ( plot.occupied ) {
        
        if( plot.pot.plant.has_value() ) {

            if( plot.pot.plant.value().lifecycle != Lifecycle::harvest ) {

                grow_plant( plot.pot.plant.value() );
            
            }
            
        }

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
    Plant &plant = plot.pot.plant.value();
    Harvest harvest;
    harvest = harvest_plant(plant);
    // TODO split pot data assignment into function 
    plot.pot.conditions.soil_comp.in_pot = false;
    plot.pot.occupied = false;
    plot.pot.plant.reset();
    
    return harvest;
}

bool is_plot_harvested( Plot &plot ) {

    if( !plot.pot.plant.has_value() ) {
        return true;
    } 
    return false;

}

bool is_plot_harvestable ( const Plot &plot ) {

    if( plot.pot.plant.has_value() ) {

        const Plant &plant = plot.pot.plant.value();

        if( plant.lifecycle == Lifecycle::harvest ) {

            if( plot.occupied && plot.pot.conditions.soil_comp.in_pot ) {

                return true;

            }
        }
    }

    return false;

}
