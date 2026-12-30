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
	std::vector<Harvest> harvest_vector;
	PlayerInventory inventory = {};
};

void update_player_weed_amount_counter( Player &player ) {

	//TODO: Fix bug where pollen gets counted as weed. do an if else for male female plants 
	float weed_amount = 0.0f;
	for ( size_t i = 0; i < player.harvest_vector.size(); i++ ) {

		for ( size_t j = 0; j < player.harvest_vector[i].flowers.size(); j++ ) {

			const Flower &flower = player.harvest_vector[i].flowers[j];
			weed_amount += flower.size * static_cast<float>( flower.quantity );

		}

	}

	player.weed_amount = weed_amount;

}

void put_harvest_in_player_inventory( Harvest &harvest, Player &player ) {

	player.harvest_vector.push_back( harvest );
	update_player_weed_amount_counter( player );

}

#endif // PLAYER_H