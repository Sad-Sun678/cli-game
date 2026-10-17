#pragma once

#include <notcurses/notcurses.h>
#include <functional>
#include <stdexcept>
#include <string>

enum class GameScreens{
    garden,
    shop,
    none
};

enum class NavId{
    shop,
    garden,
    none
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

// Channel pairs for ncplane_set_base: white text on each background color.
enum class BackgroundColor : uint64_t{
    green  = NCCHANNELS_INITIALIZER(255, 255, 255,   0, 100,   0),
    purple = NCCHANNELS_INITIALIZER(255, 255, 255, 217,   0, 255),
    orange = NCCHANNELS_INITIALIZER(255, 255, 255, 255, 140,   0),
    blue   = NCCHANNELS_INITIALIZER(255, 255, 255,   0,   0, 200),
    red    = NCCHANNELS_INITIALIZER(255, 255, 255, 200,   0,   0),
    yellow = NCCHANNELS_INITIALIZER(255, 255, 255, 200, 170,   0),
    cyan   = NCCHANNELS_INITIALIZER(255, 255, 255,   0, 150, 170),
    gray   = NCCHANNELS_INITIALIZER(255, 255, 255, 100, 100, 100),
    black  = NCCHANNELS_INITIALIZER(255, 255, 255,   0,   0,   0)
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
bool translate_abs(ncplane *plane, CellPosition &position) {
    return ncplane_translate_abs(plane, &position.y, &position.x);
}
