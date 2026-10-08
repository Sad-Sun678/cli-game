#pragma once

#include <ui_manager.h>
#include <player.h>
#include <economy.h>

// Owns the whole game state. Create it once in main and never copy or
// reassign it: button lambdas hold references into it.
struct GameManager{
    UiManager ui_manager;
    Player player;
    Economy economy;
};
