#pragma once
#include <ui_types.h>
#include <player.h>
#include <economy.h>
#include <inventory_display.h>
#include <increment_options.h>
#include <unordered_map>
#include <string>
#include <functional>

enum class SellLabel{
	add,
	subtract,
	sell,
	none
};

struct SellCounter {
	ncplane *panel;
	std::string label;
	float amount;
	Rect rect;
	uint64_t background_color;
};

struct SellOption{
	UiInteractable button;
	Rect rect;
	ncplane *panel;
	SellLabel label;
	uint64_t background_color;
};

struct SellClusterLayout{
	CellPosition starting_pos = {5,0};
	Size operator_button_size = {3,5};
	Size counter_display_size = {3,15}; 
	Size increment_button_size = {3,5};
	Size sell_button_size = {3,25};
	int button_gap = 1;
};

struct SellCluster {
	SellCounter counter;
	SellClusterLayout layout; 
	std::unordered_map<SellLabel, SellOption> button_cluster;
	IncrementOptions increment_cluster;
};

std::string convert_sell_label_to_string( const SellLabel& label ) {

	switch ( label ) {

		case( SellLabel::add ):{
			return "+";
		}

		case( SellLabel::subtract ):{
			return "-";
		}

		case( SellLabel::sell ):{
			return "Sell";
		}

		case( SellLabel::none ):{

			// this branch is literally just for the compiler.....
			return "nothing...";

		}

	}

	return "none";

}

void add_to_counter( SellCounter &counter, float step ) {
	counter.amount += step;
}

// Stops at 0 instead of going negative when the step is bigger than what's left.
void subtract_from_counter( SellCounter &counter, float step ) {

	if ( counter.amount > step ) {
		counter.amount -= step;
	} else {
		counter.amount = 0.0f;
	}

}

// Sells the counter's grams of the selected inventory row, then resets the counter.
// Does nothing with no row selected, an empty counter, or more grams than the row holds.
void sell_selected_weed( InventoryDisplay &inventory_display, SellCounter &counter, Player &player, Economy &economy ) {

	if ( !inventory_display.has_selection || counter.amount <= 0.0f ) {
		return;
	}

	const InventoryOption &selected_row = inventory_display.options[inventory_display.selected_option];
	const Flower &flower = player.harvest_vector[selected_row.harvest_index].flowers[selected_row.flower_index];

	float grams_in_row = flower.size * static_cast<float>( flower.quantity );

	if ( counter.amount > grams_in_row ) {
		return;
	}

	sell_weed( player, selected_row.harvest_index, selected_row.flower_index, counter.amount, economy.weed_price_data );
	counter.amount = 0.0f;

}

std::function<void()> decide_sell_option_action( SellOption &sell_option, SellCounter &counter, IncrementOptions &increment_cluster, InventoryDisplay &inventory_display, Player &player, Economy &economy ) {

	switch ( sell_option.label ) {

		case( SellLabel::add ):{

			// add x to on screen sell counter w/o adding more than the player has;
			return [&counter, &increment_cluster](){add_to_counter( counter, increment_cluster.amount_selected );};

		}

		case( SellLabel::subtract ):{

			// sub x to on screen sell counter w/o going negative;
			return [&counter, &increment_cluster](){subtract_from_counter( counter, increment_cluster.amount_selected );};

		}

		case( SellLabel::sell ):{

			// sell amount shown in sell counter and reset counter; 
			return [&inventory_display, &counter, &player, &economy](){sell_selected_weed( inventory_display, counter, player, economy );};

		}

		case( SellLabel::none ):{
			return[](){};
		}

	}

	return[](){};

};

Rect make_add_rect( const SellClusterLayout &cluster_layout ) {

	Rect rect; 
	int rightmost_slot = cluster_layout.starting_pos.x + cluster_layout.operator_button_size.cols + cluster_layout.counter_display_size.cols ;
	rect.position.x = rightmost_slot;
	rect.position.y = cluster_layout.starting_pos.y;
	rect.size = cluster_layout.operator_button_size;
	return rect;

};

Rect make_subtract_rect( const SellClusterLayout &cluster_layout ) {

	Rect rect; 
	rect.position = cluster_layout.starting_pos;
	rect.size = cluster_layout.operator_button_size;
	return rect;

};

Rect make_sell_button_rect( const SellClusterLayout &cluster_layout ) {

	Rect rect;
	rect.position.x = cluster_layout.starting_pos.x;
	rect.position.y = cluster_layout.starting_pos.y + cluster_layout.button_gap + cluster_layout.operator_button_size.rows;
	rect.size.cols = cluster_layout.operator_button_size.cols * 2 + cluster_layout.counter_display_size.cols;
	rect.size.rows = 3;
	return rect;  

}

Rect make_display_counter_rect( const SellClusterLayout &cluster_layout ) {

	Rect rect;
	rect.position.x = cluster_layout.starting_pos.x + cluster_layout.operator_button_size.cols;
	rect.position.y = cluster_layout.starting_pos.y;
	rect.size = cluster_layout.counter_display_size;
	return rect;

}

Rect build_sell_option_rect( SellOption &sell_option, const SellClusterLayout &cluster_layout ) {

	Rect rect; 
	switch ( sell_option.label ) {

		case( SellLabel::add ):{

			//make rect 
			rect = make_add_rect( cluster_layout );
			break;

		}

		case( SellLabel::subtract ):{

			rect = make_subtract_rect( cluster_layout );
			break;

		}

		case( SellLabel::sell ):{

			rect = make_sell_button_rect( cluster_layout );
			break;

		}

		case( SellLabel::none ):{

			rect = {};
			break;

		}

	}

	return rect;

}

void init_sell_option_interactable( SellOption &sell_option ) {

	// SellOption needs all other data initalized before this is called !~ 
	UiInteractable &ui_interactable = sell_option.button;
	ui_interactable.hitbox = {{0, 0}, sell_option.rect.size}; // the button fills its whole plane
	ui_interactable.label = convert_sell_label_to_string( sell_option.label );
	// Could add a check to only enable the button on player having anything to sell or not 
	ui_interactable.enabled = true;

};

void init_sell_option( SellOption &sell_option, const SellLabel &label, const SellClusterLayout &cluster_layout ) {

	//fills the empty sell_option in the parameter
	sell_option.label = label;
	sell_option.rect = build_sell_option_rect( sell_option, cluster_layout );
	sell_option.background_color = NCCHANNELS_INITIALIZER( 255,255,255, 255,255,0 );
	init_sell_option_interactable( sell_option );

}

SellCounter build_sell_counter( const SellClusterLayout &cluster_layout ) {

	SellCounter counter;
	counter.rect = make_display_counter_rect( cluster_layout );
	counter.amount = 0.0f;
	counter.label = float_to_string( counter.amount );
	counter.background_color = NCCHANNELS_INITIALIZER( 255,255,255,0,0,0 );
	// counter.panel = ncplane_create(screen, &options);
	return counter;

}

void init_operator_buttons( SellOption &sell_option, const SellLabel &label, const SellClusterLayout &cluster_layout, ncplane* screen ) {

	init_sell_option( sell_option, label, cluster_layout );
	std::string sell_label = convert_sell_label_to_string( label );
	Rect &label_rect = sell_option.rect;
	struct ncplane_options label_options = build_ncplane_options( label_rect.position.y, label_rect.position.x,
																label_rect.size.rows, label_rect.size.cols,
																sell_label.c_str() );
	sell_option.panel = ncplane_create( screen, &label_options );

}

void init_sell_counter( SellCounter &sell_counter, const SellClusterLayout &cluster_layout, ncplane *screen ) {

	SellCounter counter = build_sell_counter( cluster_layout );
	Rect &rect = counter.rect;
	struct ncplane_options options = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, "Sell Counter" );
	counter.panel = ncplane_create( screen, &options );
	sell_counter = counter;

}

void init_amount_buttons( IncrementOptions &increment_cluster, const SellClusterLayout &layout, ncplane *screen ) {

	float increment = 0.0f;
	int offset = 0;

	for ( int i = 0; i <= 3; i++ ) {

		Rect rect;

		rect.position.x = layout.starting_pos.x + offset + 1;
		rect.position.y = layout.starting_pos.y + layout.button_gap * 2 + layout.counter_display_size.rows + layout.sell_button_size.rows;
		rect.size.rows = layout.operator_button_size.rows;
		rect.size.cols = calculated_subdivided_button_width( layout.sell_button_size.cols, 5 );
		if ( i == 0 ) {
			increment = 1.0f;
		} else {
			increment = 5.0f * static_cast<float>( i );
		}

		std::string panel_id = "increment_button_" + std::to_string( i );
		AmountButton amount_button = build_amount_button( rect, increment );
		struct ncplane_options options = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, panel_id.c_str() );
		amount_button.panel = ncplane_create( screen, &options );
		amount_button.button.hitbox = {{0,0}, amount_button.rect.size};

		amount_button.button.enabled = true;
		increment_cluster.amount_buttons.push_back( amount_button );

		offset += layout.increment_button_size.cols + layout.button_gap;

	}

}

SellCluster build_sell_cluster( ncplane *screen ) {

	SellCluster cluster;

	for ( int i = static_cast<int>( SellLabel::add ); i < static_cast<int>( SellLabel::none ); i++ ) {

		SellOption &sell_option = cluster.button_cluster[static_cast<SellLabel>( i )]; //init in map
		SellLabel const &label = static_cast<SellLabel>( i );// get label type
		init_operator_buttons( sell_option, label, cluster.layout, screen );

	}

	init_sell_counter( cluster.counter, cluster.layout, screen );
	init_amount_buttons( cluster.increment_cluster, cluster.layout, screen );
	return cluster;

}
