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

bool player_has_seeds( Player &player ) {
	return player.seed_pouch.size() > 0;
}

bool player_has_pot( Player &player ) {
	return player.pots.size() > 0;
}

void sow_selected_seed_into_pot( Pot& pot, Player &player, size_t active_seed_index ) {

	std::vector<Seed> &pouch = player.seed_pouch;
	Seed selected_seed = pouch.at( active_seed_index ); //copy seed to avoid potential dangling reference in player.seed_pouch if erase ever is called out of order

	sow_seed( selected_seed, pot );
	pot.occupied = true;
	pouch.erase( pouch.begin() + static_cast<int>(active_seed_index) );

}

void cull_empty_wet_slots( Player &player ) {

	std::vector<size_t> empty_harvest_indexes = {};

	for ( size_t i = 0; i < player.inventory.wet_product.size(); i++ ) {
		if ( player.inventory.wet_product.at( i ).flowers.empty() ){
			empty_harvest_indexes.push_back( i );
		}
	}
	// remove empty harvest vectors
	for( size_t j = empty_harvest_indexes.size(); j > 0; j-- ) {
		player.inventory.wet_product.erase( player.inventory.wet_product.begin() + static_cast<int>( empty_harvest_indexes[j - 1] ) );
	}

}

#endif // PLAYER_H
