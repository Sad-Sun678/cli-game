#pragma once

#ifndef ECONOMY_H
#define ECONOMY_H
#include <variant>
#include <vector>
#include <sim/player.h>


struct WeedPriceData{
	float street_price = 23.0f;
	float grams_sold_during_moving_period = 0.0f;
	float oversupply_price_discount = 0.0f;
	// Placeholder tuning: the discount grows 1% for every 1% of saturation_grams sold, up to the cap.
	float saturation_grams = 200.0f;
	float max_oversupply_discount = 0.5f;
};
struct Economy{
	WeedPriceData weed_price_data;
};
struct ShopInventory{
	std::vector<std::variant<Seed, Pot>> items = {}; 
};
struct Shop{
	ShopInventory inventory;
};

float calculate_single_flower_value( Flower &flower, WeedPriceData &weed_price_data ) {

	float total_value = 0.0f;
	float discount_factor = 0.0f;
	if ( flower.flower_type == FlowerType::bud ) {

		total_value = flower.size * weed_price_data.street_price;  
		discount_factor = weed_price_data.oversupply_price_discount * total_value;
		return total_value -= discount_factor;

	} 

	return total_value; 

}

float calculate_oversupply_discount( float grams_sold, const WeedPriceData &price_data ) {

	float discount = grams_sold / price_data.saturation_grams;
	if ( discount > price_data.max_oversupply_discount ) {
		discount = price_data.max_oversupply_discount;
	}

	return discount;

}

// How many of this sale's grams land before the discount hits its cap. The rest pay the cap.
float calculate_grams_below_cap( float amount, const WeedPriceData &price_data ) {

	float grams_where_cap_starts = price_data.max_oversupply_discount * price_data.saturation_grams;
	float grams_below_cap = grams_where_cap_starts - price_data.grams_sold_during_moving_period;
	if ( grams_below_cap < 0.0f ) {
		grams_below_cap = 0.0f;
	}

	if ( grams_below_cap > amount ) {
		grams_below_cap = amount;
	}

	return grams_below_cap;

}

// Below the cap the discount climbs steadily, so the average of its start and end value
// is exactly what those grams would pay if sold one at a time.
float calculate_climbing_discount( float grams_below_cap, const WeedPriceData &price_data ) {

	float grams_sold_before_sale = price_data.grams_sold_during_moving_period;
	float discount_at_start_of_climb = calculate_oversupply_discount( grams_sold_before_sale, price_data );
	float discount_at_end_of_climb = calculate_oversupply_discount( grams_sold_before_sale + grams_below_cap, price_data );
	return ( discount_at_start_of_climb + discount_at_end_of_climb ) / 2.0f;

}

// Worked out before the sale changes the market, and split at the cap, so one big sale
// takes the same penalty as the same grams sold in small pieces.
float calculate_sale_money( float amount, const WeedPriceData &price_data ) {

	float grams_below_cap = calculate_grams_below_cap( amount, price_data );
	float grams_at_cap = amount - grams_below_cap;
	float climbing_discount = calculate_climbing_discount( grams_below_cap, price_data );

	float money_below_cap = grams_below_cap * price_data.street_price * ( 1.0f - climbing_discount );
	float money_at_cap = grams_at_cap * price_data.street_price * ( 1.0f - price_data.max_oversupply_discount );
	return money_below_cap + money_at_cap;

}

void record_sale_in_market( float amount, WeedPriceData &price_data ) {

	price_data.grams_sold_during_moving_period += amount;
	price_data.oversupply_price_discount = calculate_oversupply_discount( price_data.grams_sold_during_moving_period, price_data );

}

// The flower stands for `quantity` flowers of average `size`, so the grams come off the
// average size and the count stays the same. A sold-out flower leaves the harvest.
void remove_grams_from_flower( Player &player, size_t harvest_index, size_t flower_index, float amount ) {
	//TODO: change the vector to point at the dry one after thats been rigged in
	std::vector<Flower> &flowers = player.inventory.wet_product[harvest_index].flowers;
	Flower &flower = flowers[flower_index];
	float grams_left = flower.size * static_cast<float>( flower.quantity ) - amount;
	flower.size = grams_left / static_cast<float>( flower.quantity );

	// Float subtraction can leave a sliver like 0.0000001g behind, so anything under this counts as sold out.
	const float sold_out_grams = 0.001f;
	if ( grams_left < sold_out_grams ) {

		// `flower` points into this vector, so it can't be used after the erase.
		flowers.erase( flowers.begin() + static_cast<long>( flower_index ) );

	}

}

// harvest_index / flower_index are the selected inventory row's, amount is in grams.
void sell_weed( Player &player, size_t harvest_index, size_t flower_index, float amount, WeedPriceData &price_data ) {
	//TODO: change the vector to point at the dry one after thats been rigged in

	//THIS WILL NEVER BE CALLED WITHOUT CHECKING IF SELLING MORE THAN THEY HAVE
	const Flower &flower = player.inventory.wet_product[harvest_index].flowers[flower_index];
	if ( flower.flower_type != FlowerType::bud ) {
		return; // same rule as calculate_single_flower_value: only buds are worth anything
	}

	if ( flower.quantity == 0 ) {
		return; // nothing to sell, and remove_grams_from_flower would divide by zero
	}

	player.money += calculate_sale_money( amount, price_data );
	record_sale_in_market( amount, price_data );
	remove_grams_from_flower( player, harvest_index, flower_index, amount );
	update_player_weed_amount_counter( player );

}

#endif // ECONOMY_H