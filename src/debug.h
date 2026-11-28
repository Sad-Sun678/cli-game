#pragma once

// Debug scaffolding: starting player, test inventory, on-screen debug text.
// Kept in one file so it can be changed in one space. 

#include <string>
#include <vector>
#include <player.h>
#include <ui_types.h>

Pot init_debug_pot() {

	Pot pot;
	pot.name = "Debug Pot";
	pot.value = 3.0f;
	pot.water_level = 100.0f;
	return pot;

};

Player create_player() {

	Player player;
	player.name = "John Ouid";
	player.money = 100.0f;
	player.weed_amount = 0.0f;
	player.seed_pouch = {};
	player.harvest_vector = {};

	return player;

}

void push_debug_pot( std::vector<Pot> &pots, Pot &pot ) {
	pots.push_back( pot );
}

void push_debug_seed( std::vector<Seed> &seed_pouch, Seed &seed ) {
	seed_pouch.push_back( seed );
}

void init_debug_inventory( std::vector<Seed> &player_seed_pouch, std::vector<Pot> &player_pots ) {

	for ( int i = 0; i < 10; i++ ) {
		Seed debug_seed;
		debug_seed.name = "Debug_Seed_" + std::to_string(i);
		Pot pot = init_debug_pot();
		
		push_debug_seed( player_seed_pouch, debug_seed );
		push_debug_pot( player_pots, pot );

	};

}

void show_debug_message( ncplane* main_screen, const std::string &message ) {

	CellPosition debug_location = {10,60};
	ncplane_putstr_yx( main_screen, debug_location.y, debug_location.x, message.c_str() );

}
