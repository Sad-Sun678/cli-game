#pragma once

#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <plants.h>

struct Player {
    const std::string name;
    float weed_amount;
    float money;
    std::vector<Seed> seed_pouch;
};

#endif // PLAYER_H