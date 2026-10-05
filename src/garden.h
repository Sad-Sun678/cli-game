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



void init_garden_panel(ncplane *screen, Garden &garden) {
    int rows = static_cast<int>(garden.plots.size());
    int cols = rows > 0 ? static_cast<int>(garden.plots[0].size()) : 0;
    struct ncplane_options garden_plane_opts = init_ncplane_options(garden.garden_rect.position.y, garden.garden_rect.position.x, rows, cols, "garden");
    ncplane *garden_plane = ncplane_create(screen, &garden_plane_opts);
    garden.panel = garden_plane;
    draw_garden_panel(garden);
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
