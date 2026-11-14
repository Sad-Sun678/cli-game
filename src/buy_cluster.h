#pragma once
#include <ui_types.h>
#include <plants.h>
#include <economy.h>
#include <increment_options.h>
#include <vector>
#include <string>
#include <algorithm>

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
