#pragma once
#include <debug.h>
#include <ui_types.h>
#include <player.h>
#include <economy.h>
#include <inventory_display.h>
#include <unordered_map>
#include <vector>
#include <algorithm>

enum class SellLabel{
	add,
	subtract,
	sell,
	none
};
struct ShopInventory{
	std::vector<Pot> pot_stocks = {};
	std::vector<Seed> seed_stocks = {};
};
struct Shop{
	ShopInventory inventory;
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

struct AmountButton{
	UiInteractable button;
	Rect rect;
	ncplane *panel;
	float amount;
	uint64_t background_color;
	uint64_t selected_color; // used instead of background_color while this button's amount is the selected step
};

struct IncrementOptions{
	std::vector<AmountButton> amount_buttons;
	float amount_selected = 1.0f;
};
//TODO START CONSTRUCTION ON FOR SALE SIDE OF SHOP SCREEN - {*4}

struct BuyClusterLayout{
	CellPosition starting_pos = {5, 100};
	Size amount_button_size = {3,5};
	Size counter_display_size = {3, 10};
	Size checkout_button_size = {6, 15};
	int button_padding = 1;
	int row_cap = 4;
};

struct SeedButton{
	Seed seed = {};
	Rect rect = {};
	UiInteractable button;
	IncrementOptions increment_options;
};

// Left-to-right layout of a pot button. Each value is an index into PotButton's
// component_rects / component_plane_ptrs. Unscoped so it converts to size_t for .at().
enum PotButtonSlot : size_t {
	pot_slot_minus = 0,
	pot_slot_counter = 1,
	pot_slot_plus = 2,
	pot_slot_count = 3
};

struct OperatorButton{
	UiInteractable button;
	PotButtonSlot slot = pot_slot_minus;
};

struct PotButton{
	Pot pot = {};
	std::vector<Rect> component_rects;
	std::vector<OperatorButton> operator_buttons;
	std::vector<ncplane*> component_plane_ptrs; 
	int amount_label = 0;
};

struct ForSaleButtons{
	std::vector<SeedButton> seed_buttons = {};
	std::vector<PotButton> pot_buttons = {};
	//need to track some kind of index so I know what the player is 
};

struct BuyCluster{
	ForSaleButtons for_sale_buttons;
	bool needs_refresh = false;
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

struct ShopCluster{
	BuyCluster buy_options;
	SellCluster sell_options;
	InventoryDisplay inventory_display;
};

struct ShopScreen{
	ncplane *root; // full-terminal parent of every shop plane; moved off-screen to hide the screen
	GameScreens key = GameScreens::shop;
	ShopCluster shop_cluster;
	BuyCluster buy_cluster;
	std::vector<Shop> shops;
	size_t active_shop_index = 0;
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

AmountButton build_amount_button( const Rect &rect, float &increment_amount ) {

	AmountButton amount_button;
	amount_button.rect = rect;
	amount_button.amount = increment_amount;
	amount_button.background_color = NCCHANNELS_INITIALIZER( 255,255,255,200,0,0 );
	amount_button.selected_color = NCCHANNELS_INITIALIZER( 255,255,255,240,0,0 );
	return amount_button;

}

void set_increment( IncrementOptions &increment_cluster, const float &increment ) {
	increment_cluster.amount_selected = increment;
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

void assign_pot_button_rects( BuyClusterLayout &layout, int row_count, std::vector<Rect> &rects) {

	rects.resize( pot_slot_count );

	int row_y = layout.starting_pos.y + ( ( layout.amount_button_size.rows + layout.button_padding ) * row_count );

	Rect &minus_rect = rects.at( pot_slot_minus );
	minus_rect.position = { .y = row_y, .x = layout.starting_pos.x };
	minus_rect.size = layout.amount_button_size;

	Rect &counter_rect = rects.at( pot_slot_counter );
	counter_rect.position = { .y = row_y, .x = layout.starting_pos.x + layout.amount_button_size.cols };
	counter_rect.size = layout.counter_display_size;

	Rect &plus_rect = rects.at( pot_slot_plus );
	plus_rect.position = { .y = row_y, .x = layout.starting_pos.x + layout.amount_button_size.cols + layout.counter_display_size.cols };
	plus_rect.size = layout.amount_button_size;

}

OperatorButton build_pot_operator_button( const PotButton &pot_button, PotButtonSlot slot, const std::string &label ) {

	OperatorButton operator_button;

	operator_button.slot = slot;
	operator_button.button.hitbox = pot_button.component_rects.at( slot );
	operator_button.button.enabled = true;
	operator_button.button.label = label;
	operator_button.button.on_click = [](){};

	return operator_button;

}

void assign_pot_operator_buttons( PotButton &pot_button ) {

	pot_button.operator_buttons.push_back( build_pot_operator_button( pot_button, pot_slot_minus, "-" ) );
	pot_button.operator_buttons.push_back( build_pot_operator_button( pot_button, pot_slot_plus, "+" ) );

}

void init_pot_button_plane( PotButton &pot_button , ncplane *screen ) {

	for( size_t j = 0; j < pot_button.component_rects.size(); j++ ) {

		Rect &rect = pot_button.component_rects.at( j );
		std::string plane_id = "component_planes_of_pot_button_" + std::to_string( j ); // this is kind of a pointless name for debugging purposes
		struct ncplane_options plane_options = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, plane_id.c_str() );
		pot_button.component_plane_ptrs.push_back( ncplane_create( screen, &plane_options ) );

	}

}

BuyCluster build_buy_cluster( Shop &shop, ncplane *screen ) {

	BuyCluster cluster;
	BuyClusterLayout layout;
	ForSaleButtons &for_sale_buttons = cluster.for_sale_buttons;


	for( size_t i = 0, row_count = 0; i < shop.inventory.pot_stocks.size(); i++, row_count++ ) {

		PotButton pot_button;

		if ( static_cast<int>( row_count ) > layout.row_cap ) {
			//exit conditon
			break;
		}

		Pot &pot = shop.inventory.pot_stocks.at( i );

		pot_button.pot = pot;
		assign_pot_button_rects( layout, static_cast<int>( row_count ), pot_button.component_rects );
		assign_pot_operator_buttons( pot_button );

		for_sale_buttons.pot_buttons.push_back( pot_button );
	}   

	for( size_t i = 0; i < for_sale_buttons.pot_buttons.size(); i++ ) {

		PotButton &pot_button = for_sale_buttons.pot_buttons.at( i ); 

		init_pot_button_plane( pot_button, screen );

	}

	return cluster;

}

void draw_buy_cluster(BuyCluster &buy_cluster) {

	int color_offset = 75;

	for(size_t i = 0; i < buy_cluster.for_sale_buttons.pot_buttons.size(); i++){

		for ( size_t j = 0; j < buy_cluster.for_sale_buttons.pot_buttons.at( i ).component_plane_ptrs.size(); j++ ) {
			int offset = color_offset * static_cast<int>( j );
			ncplane_set_base( buy_cluster.for_sale_buttons.pot_buttons.at( i ).component_plane_ptrs.at( j ), " ", 0, NCCHANNELS_INITIALIZER(255,255,255,255,255,std::min(255 , offset )));
		}

		for ( size_t k = 0; k < buy_cluster.for_sale_buttons.pot_buttons.at( i ).operator_buttons.size(); k++ ) {
			
			int label_y = calculate_centered_x( buy_cluster.for_sale_buttons.pot_buttons.at( i ).operator_buttons.at( k ).button.hitbox.size.rows, 1 ); // holy dot operator, batman!
			int label_x = calculate_centered_x( buy_cluster.for_sale_buttons.pot_buttons.at( i ).operator_buttons.at( k ).button.hitbox.size.cols, 1 );
			std::string label = buy_cluster.for_sale_buttons.pot_buttons.at( i ).operator_buttons.at( k ).button.label;

			PotButtonSlot slot = buy_cluster.for_sale_buttons.pot_buttons.at( i ).operator_buttons.at( k ).slot;
			ncplane* button_parent = buy_cluster.for_sale_buttons.pot_buttons.at( i ).component_plane_ptrs.at( slot );
			ncplane_putstr_yx( button_parent, label_y, label_x, label.c_str() );

		}

	}

}

ShopCluster build_shop_cluster( ncplane *screen ) {

	ShopCluster cluster; 
	cluster.sell_options = build_sell_cluster( screen );
	return cluster;

}

void init_shop_screen( ShopScreen &shop_screen, ncplane *screen ) {

	shop_screen.key = GameScreens::shop;
	shop_screen.shop_cluster = build_shop_cluster( screen );

	Shop shop; 

	for ( int i = 0; i < 10; i++) {
		shop.inventory.pot_stocks.push_back( init_debug_pot() );
	}

	shop_screen.shops.push_back(shop); 
	shop_screen.buy_cluster = build_buy_cluster( shop_screen.shops.at( shop_screen.active_shop_index ) ,screen );

}

void draw_action_buttons( ShopCluster &cluster ) {

	for ( auto i = cluster.sell_options.button_cluster.begin(); i != cluster.sell_options.button_cluster.end(); i++ ) {

		SellOption &sell_option = i -> second;
		std::string label = convert_sell_label_to_string( sell_option.label );
		// calculate_centered_x works for rows too: the text is 1 row tall
		int label_y = calculate_centered_x( sell_option.rect.size.rows, 1 );
		int label_x = calculate_centered_x( sell_option.rect.size.cols, static_cast<int>( label.length() ) );

		ncplane_putstr_yx( sell_option.panel, label_y, label_x, label.c_str() );
		ncplane_set_base( sell_option.panel, " ", 0, sell_option.background_color );

	}

}

void draw_sell_amount_increment_buttons( ShopCluster &cluster ) {

	for ( auto i  = cluster.sell_options.increment_cluster.amount_buttons.begin(); i < cluster.sell_options.increment_cluster.amount_buttons.end(); i++ ) {

		bool is_selected = i->amount == cluster.sell_options.increment_cluster.amount_selected;
		uint64_t button_color = is_selected ? i->selected_color : i->background_color;
		ncplane_set_base( i->panel, " ", 0, button_color );
		int label_y = calculate_centered_x( i ->rect.size.rows, 1 );
		int label_x = calculate_centered_x( i ->rect.size.cols, static_cast<int>( float_to_string( i->amount ).length() ) );
		ncplane_putstr_yx( i->panel, label_y, label_x, float_to_string( i->amount ).c_str() );

	}

}

void draw_sell_counter( ShopCluster &cluster ) {

	ncplane_set_base( cluster.sell_options.counter.panel, " ", 0, cluster.sell_options.counter.background_color );
	int count_y = calculate_centered_x( cluster.sell_options.counter.rect.size.rows, 1 );
	int count_x = calculate_centered_x( cluster.sell_options.counter.rect.size.cols, static_cast<int>( float_to_string( cluster.sell_options.counter.amount ).length() ) );
	ncplane_putstr_yx( cluster.sell_options.counter.panel, count_y, count_x, float_to_string( cluster.sell_options.counter.amount ).c_str() );

}
