#pragma once
#include <sim/plants.h>
#include <cmath>

void decrement_flower_weights( std::vector<Flower> &flowers_to_dry, float drying_rate ) {

	for ( Flower &flower : flowers_to_dry ) {
		if(!flower.has_been_in_dryer){
			flower.target_dry_weight = flower.size * 0.25f;
			flower.has_been_in_dryer = true; 
		}

		if( flower.size > flower.target_dry_weight && flower.drying_stage != DryingStage::dried ) {

			flower.size *= drying_rate;
			flower.drying_stage = DryingStage::drying;

		} else if( flower.drying_stage != DryingStage::dried ) {
			flower.size = flower.target_dry_weight;
			flower.drying_stage = DryingStage::dried;
		}
		
	}

}