#pragma once

#include <notcurses/notcurses.h>
#include <functional>
#include <stdexcept>
#include <string>

enum class GameScreens{
    garden,
    none
};

enum class NavId{
    shop,
    none
};

enum class PanelName{
    garden_panel,
    dialog_panel,
    nav_cluster
};

enum class InteractionType{
    garden_panel,
    dialog_panel,
    nav_panel,
    none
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

struct Size {
    int rows;
    int cols;
};

struct Rect{
    CellPosition position;
    Size size;
};
struct UiPanel {
    Rect rect;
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
struct PanelPositionData{
    GameScreens game_screen;
    PanelName panel_name;
    UiPanel panel_data;
};

struct PositionManager{
    std::unordered_map<GameScreens, std::unordered_map<PanelName, UiPanel>> panel_pos_map;
    std::vector<PanelPositionData> panel_data_initialization_vector;
};

bool translate_abs(ncplane *plane, CellPosition &position) {
    return ncplane_translate_abs(plane, &position.y, &position.x);
}
