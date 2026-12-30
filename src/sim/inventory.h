#pragma once
#include <cassert>
#include <cstddef>
#include <sim/plants.h>
#include <vector>

struct PlayerInventory{
	std::vector<Flower> dried_product = {};
	std::vector<Harvest> wet_product = {};
};
bool same_flower( Flower &flower_a , Flower &flower_b ) {
	return flower_a.name == flower_b.name && flower_a.tier == flower_b.tier && flower_a.size == flower_b.size;
}
void put_weed_in_inventory( Flower &flower, std::vector<Flower> &dried_product_inventory ) {
	
	assert(flower.drying_stage == DryingStage::dried && "flower lifecycle stage cannot be added to dried inventory");


	for ( size_t i = 0; i < dried_product_inventory.size(); i++ ) {

		Flower &dried_flower = dried_product_inventory.at( i );

		if ( same_flower( flower, dried_flower ) ) {
			dried_flower.quantity += flower.quantity;
			return;
		} 

	}

	dried_product_inventory.push_back( flower );

}