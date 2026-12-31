#pragma once

// Debug scaffolding: starting player, test inventory, on-screen debug text.
// Kept in one file so it can be changed in one space. 

#include "sim/plants.h"
#include <string>
#include <vector>
#include <sim/player.h>
#include <sim/economy.h>
#include <ui/ui_types.h>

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
	player.inventory = {};

	return player;

}

void push_debug_pot( std::vector<Pot> &pots, Pot &pot ) {
	pots.push_back( pot );
}

void push_debug_seed( std::vector<Seed> &seed_pouch, Seed &seed ) {
	seed_pouch.push_back( seed );
}

void init_debug_inventory( std::vector<Seed> &player_seed_pouch, std::vector<Pot> &player_pots ) {

	for ( int i = 0; i < 1; i++ ) {
		Seed debug_seed;
		debug_seed.name = "Debug_Seed_" + std::to_string(i);
		Pot pot = init_debug_pot();
		
		push_debug_seed( player_seed_pouch, debug_seed );
		push_debug_pot( player_pots, pot );

	};

}

Flower make_debug_flower( const std::string &name, int tier, float size, float quality, int quantity ) {

	Flower flower;
	flower.tier = tier; // 0 is the top tier, 2 the bottom, same as resolve_flower_tier
	flower.size = size;
	flower.quality = quality;
	flower.growth_progress = 100.0f;
	flower.quantity = quantity;
	flower.flower_type = FlowerType::bud;
	flower.name = name;
	return flower;

}

// Two finished harvests so the drying screen's weed picker has rows to draw.
// The second one has no top tier, the way a real harvest leaves out tiers it didn't produce.
void init_debug_harvests( Player &player ) {

	Harvest fast_bloom_harvest;
	fast_bloom_harvest.genetics.name = "Fast Bloom";
	fast_bloom_harvest.flowers.push_back( make_debug_flower( fast_bloom_harvest.genetics.name, 0, 2.5f, 90.0f, 4 ) );
	fast_bloom_harvest.flowers.push_back( make_debug_flower( fast_bloom_harvest.genetics.name, 1, 1.5f, 65.0f, 10 ) );
	fast_bloom_harvest.flowers.push_back( make_debug_flower( fast_bloom_harvest.genetics.name, 2, 0.75f, 35.0f, 6 ) );

	Harvest heavy_yield_harvest;
	heavy_yield_harvest.genetics.name = "Heavy Yield";
	heavy_yield_harvest.flowers.push_back( make_debug_flower( heavy_yield_harvest.genetics.name, 1, 3.0f, 70.0f, 8 ) );
	heavy_yield_harvest.flowers.push_back( make_debug_flower( heavy_yield_harvest.genetics.name, 2, 1.25f, 40.0f, 12 ) );

	put_harvest_in_player_inventory( fast_bloom_harvest, player );
	put_harvest_in_player_inventory( heavy_yield_harvest, player );

}

// Pots only differ by name and price for now: the growth sim doesn't read Pot::conditions yet.
void init_debug_shop_inventory( ShopInventory &inventory ) {

	Seed fast_seed;
	fast_seed.name = "Fast Bloom";
	fast_seed.value = 25.0f;
	fast_seed.known_gender = Gender::female;
	fast_seed.genetics.name = "Fast Bloom";
	fast_seed.genetics.growth_mult = 1.5f;
	fast_seed.genetics.grow_time = 70.0f;
	fast_seed.genetics.max_flower_size = 8.0f;
	fast_seed.genetics.hardiness_val = 0.8f;

	Seed heavy_seed;
	heavy_seed.name = "Heavy Yield";
	heavy_seed.value = 60.0f;
	heavy_seed.known_gender = Gender::female;
	heavy_seed.genetics.name = "Heavy Yield";
	heavy_seed.genetics.growth_mult = 0.8f;
	heavy_seed.genetics.grow_time = 140.0f;
	heavy_seed.genetics.branch_mult = 1.5f;
	heavy_seed.genetics.max_flower_size = 14.0f;
	heavy_seed.genetics.hardiness_val = 1.2f;

	Pot plastic_pot = init_debug_pot();
	plastic_pot.name = "Plastic Pot";
	plastic_pot.value = 5.0f;

	Pot clay_pot = init_debug_pot();
	clay_pot.name = "Clay Pot";
	clay_pot.value = 15.0f;

	inventory.items.push_back( fast_seed );
	inventory.items.push_back( heavy_seed );
	inventory.items.push_back( plastic_pot );
	inventory.items.push_back( clay_pot );

}

void show_debug_message( ncplane* main_screen, const std::string &message ) {

	CellPosition debug_location = {10,60};
	ncplane_putstr_yx( main_screen, debug_location.y, debug_location.x, message.c_str() );

}
