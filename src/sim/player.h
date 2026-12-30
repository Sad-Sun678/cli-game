#pragma once

#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <sim/plants.h>
#include <sim/inventory.h>

struct Player {
	std::string name;
	float weed_amount;
	float money;
	std::vector<Seed> seed_pouch;
	size_t selected_pot = 0;
	std::vector<Pot> pots;
	PlayerInventory inventory = {};
};

// Counts dried product only, so the number shown is what the player can sell.
void update_player_weed_amount_counter( Player &player ) {

	//TODO: Fix bug where pollen gets counted as weed. do an if else for male female plants 
	float weed_amount = 0.0f;
	for ( const Flower &flower : player.inventory.dried_product ) {
		weed_amount += flower.size * static_cast<float>( flower.quantity );
	}

	player.weed_amount = weed_amount;

}

void put_harvest_in_player_inventory( Harvest &harvest, Player &player ) {

	player.inventory.wet_product.push_back( harvest );

}

#endif // PLAYER_H