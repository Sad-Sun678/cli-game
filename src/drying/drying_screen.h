#pragma once 
#include "drying/drying_withdraw.h"
#include "sim/plants.h"
#include <cstdint>
#include <ui/ui_types.h>
#include <sim/player.h>
#include <sim/drying.h>
#include <drying/drying_layout.h>
#include <drying/drying_rack.h>
#include <drying/drop_down_menu.h>
#include <drying/amount_spinner.h>
#include <drying/slot_contents.h>
#include <notcurses/notcurses.h>
#include <cassert>
#include <string>
#include <unordered_map>
#include <vector>

// ---- Types: popup ----

enum PopupComponentType : size_t {
	weed_select = 0,
	total_component_count = 1
};

struct PopupInteractable{
	ncplane *plane;
	PopupComponentType type;
	Rect rect;
	UiInteractable button;
};

struct DryingPopup{
	ncplane *background;
	DropDownMenu drop_down_menu;
	AmountSpinner amount_spinner;
	bool show_drop_down = false;
	bool show_amount_spinner = false; 
	bool show_slot_selection_marker = false;
	std::vector<PopupInteractable> interactable_components;
};

// ---- Types: screen ----

struct DryingScreen{
	ncplane *root = nullptr;
	GameScreens key = GameScreens::drying;
	std::vector<DryingRack> drying_racks = {};
	DryingPopup fill_slot_popup = {};
	SlotContentsPopup slot_contents_popup = {};
	DryingWithdrawMenu withdraw_menu = {};
	bool withdraw_menu_open = false;
	bool fill_slot_popup_open = false;
	bool slot_contents_popup_open = false;
	bool needs_refresh = false;
	size_t selected_rack = 0;
	int drying_rack_count = 1;
	DryingScreenLayout layout = {};	
	DryingSlotSelection selected_slot = {};
	std::vector<ncplane*> initialized_planes = {};
};
// ----- Withdraw menu setup ------- 
void destroy_planes(std::vector<ncplane*> &planes) {
	for( ncplane* &plane : planes ) {
		ncplane_destroy( plane );
	}
}
void init_listing_tier_map_keys( std::unordered_map<int, float> &tier_weights, std::vector<Flower> &slot_contents, std::string &strain_selection ) {

	for ( Flower &flower : slot_contents ) {

		if ( flower.drying_stage == DryingStage::dried && strain_selection == flower.name ) {

			tier_weights.insert({flower.tier, 0.0f});

		}

	}

}
void init_listing_tier_map_values( std::unordered_map<int, float> &tier_weights, std::vector<Flower> &slot_contents, std::string &strain_selection ) {

	for ( Flower &flower : slot_contents ) {

		if ( flower.drying_stage == DryingStage::dried && strain_selection == flower.name) {

			assert( tier_weights.contains(flower.tier) && "flowers' tier not in tier_weights keys" );

			if ( tier_weights.contains(flower.tier) ) {
				tier_weights[flower.tier] += flower.size * static_cast<float>( flower.quantity );
			}

		}
	}

}
std::unordered_map<int, float> build_listing_tier_map( std::vector<Flower> &slot_contents, std::string &strain_selection ) {

	std::unordered_map<int, float> tier_weights = {};

	init_listing_tier_map_keys( tier_weights, slot_contents, strain_selection );
	init_listing_tier_map_values( tier_weights, slot_contents, strain_selection );

	return tier_weights;

}
std::vector<WithdrawListing> build_withdraw_listings_for_menu(std::vector<Flower> &slot_contents, std::string &strain_selection) {

	std::unordered_map<int, float> tier_weights = build_listing_tier_map(slot_contents, strain_selection );

	std::vector<WithdrawListing> listings; 
	// turn map into object
	size_t index = 0;

	for ( auto& [ tier, weight ] : tier_weights ) {

		listings.push_back( construct_withdraw_listing( strain_selection, float_to_string( weight ), tier, index ) );
		index++;
		
	}

	return listings;
}
size_t calculate_longest_listing_chars( std::vector<WithdrawListing> &menu_listings ) {
	size_t longest_name = 0;

	for ( WithdrawListing &withdraw_listing : menu_listings ) {
		if ( withdraw_listing.item_name.size() > longest_name ) {
			longest_name = withdraw_listing.item_name.size();
		}
	}
	return longest_name;
}
std::vector<Rect> build_listing_rects( std::vector<WithdrawListing> &listings, WithdrawMenuLayout &layout ) {

	std::vector<Rect> listing_rects = {};

	int y_offset = 0;
	size_t longest_name = calculate_longest_listing_chars( listings );

	for ( size_t i = 0; i < listings.size(); i++ ) {

		Rect listing_rect = {};
		listing_rect.position = layout.anchor_pos;
		listing_rect.position.y += y_offset; 

		// check this shit out 
		listing_rect.size.cols = [&]() {
			if ( layout.max_listing_size.cols > static_cast<int>(longest_name) ) {
				return layout.max_listing_size.cols;
			}
			return static_cast<int>(longest_name);
		}() ; 	// yeah.... i can just use std::min(a ,b) :(
				// like if you're a loser who cant handle a lambda you'd do that

		listing_rect.size.rows = layout.max_listing_size.rows ;

		y_offset += listing_rect.size.rows;

		listing_rects.push_back( listing_rect );

	}

	return listing_rects;

}
std::vector<ncplane*> build_listing_display_planes( std::vector<Rect> &display_rects, ncplane* &drying_screen_root ) {
	std::vector<ncplane*> display_planes = {};

	for( Rect &listing_rect : display_rects ) {

		ncplane* listing_plane = build_ncplane( listing_rect, "withdraw_listing", drying_screen_root );
		display_planes.push_back( listing_plane );

	}
	return display_planes;
}
void init_withdraw_menu( DryingScreen &drying_screen ) {
	// kill stale planes before build
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );

	DryingWithdrawMenu menu = {};

	if( !drying_screen.withdraw_menu.display_planes.empty() ){
		destroy_planes( drying_screen.withdraw_menu.display_planes );
	}


	menu.strain_selection = drying_screen.withdraw_menu.strain_selection;
	menu.listings = build_withdraw_listings_for_menu( selected_slot.contents, menu.strain_selection );
	menu.display_rects = build_listing_rects( menu.listings, drying_screen.layout.withdraw );

	/*
	"Anyways bro, it wasn't until I started tracking my protein and my calories,
	that's when I started gaining muscle, until then I was training hard,
	but i wasn't seeing much progress."
	*/

	// turn rects into planes 

	for( size_t i = 0; i < menu.listings.size(); i++ ) {
		menu.listings.at( i ).index = i;
	}

	menu.display_planes = build_listing_display_planes(menu.display_rects, drying_screen.root );
	menu.needs_rebuild = false;

	drying_screen.withdraw_menu = menu;

}

// ---- Rack setup ----

/* fills drying rack vector with slots based off initialized drying screen rack count and slot counts */
void fill_drying_slots( DryingScreen &drying_screen ) {

	for ( int j = 0; j < drying_screen.drying_rack_count; j++ ) {

		DryingRack rack;
		drying_screen.drying_racks.push_back( rack );
		
		for ( size_t i = 0; i < drying_screen.drying_racks.at( static_cast<size_t>( j ) ).slot_count; i++ ) {

			RackSlot slot;
			drying_screen.drying_racks.at( static_cast<size_t>( j ) ).slots.push_back( slot );

		}

	}

}

/* init rects, component planes & component slots for drying slot at target index */
void init_slot_data( CellPosition &offset, int &slot_gap, size_t index, DryingScreen &drying_screen, ncplane *screen ) {

	DryingScreenLayout &layout = drying_screen.layout;
	RackSlot &rack_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( index );

	// resize vector 
	std::vector<Rect> &rects = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( index ).component_rects;
	rects.resize( total_component_slot_count );

	calculate_drying_slot_offsets( offset, slot_gap, index, layout );

	// Declare & position rects
	init_drying_screen_rects( rects, layout, offset.y, offset.x, slot_gap );

	// Increment offsets 

	// init planes to vector
	for ( size_t j = 0; j < rects.size(); j++ ) {
		init_drying_screen_component_plane( rects.at( j ), "component_rect_of_drying_rack", screen, rack_slot.component_plane_ptrs );
	}

	// construct button_components & assign
	for ( size_t k = 0; k < total_component_slot_count; k++ ) {
		rack_slot.clickable_components.push_back( build_drying_slot_component( static_cast<DryingRackComponentType>( k ), drying_screen.drying_racks.at( drying_screen.selected_rack ), " ", index ) );
	}

	rack_slot.parent_rack_index = drying_screen.selected_rack;
	rack_slot.slot_index = index;

}

void init_drying_slots( DryingScreen &drying_screen, ncplane* screen ) {

	DryingScreenLayout &layout = drying_screen.layout;

	fill_drying_slots( drying_screen );

	CellPosition offset = {
		.y = 0,
		.x = 0
	};
	
	int slot_gap = layout.slot.slot_gap;
	
	// fill slot data
	for ( size_t i = 0; i < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.size(); i++ ) {
		init_slot_data( offset, slot_gap, i, drying_screen, screen );

		for ( ncplane *plane : drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs ) {
			drying_screen.initialized_planes.push_back( plane );
		}

	}

} 

// ---- Popup setup ----

PopupInteractable construct_popup_interactable( ncplane *plane, PopupComponentType type, Rect &rect, UiInteractable &button ) {

	PopupInteractable interactable;

	interactable.plane = plane;
	interactable.type = type;
	interactable.rect = rect;
	interactable.button = button;  

	return interactable;

}

Rect build_weed_select_rect( DryingScreenLayout &layout ) {

	Rect subrect = {

		.position = {
			.y = layout.popup.dialog_background_rect.position.y + layout.popup.selection_rect_y_offset,
			.x = layout.popup.dialog_background_rect.position.x + calculate_centered( layout.popup.dialog_background_rect.size.cols, layout.popup.selection_rect_size.cols )
		},

		.size = layout.popup.selection_rect_size
		
	};

	return subrect;
}

void init_popup_background( DryingScreen &drying_screen, ncplane *screen ) {

	DryingScreenLayout &layout = drying_screen.layout;
	Rect popup_rect = layout.popup.dialog_background_rect;

	ncplane *popup_plane = build_ncplane( popup_rect, "drying amount dialog", screen );

	drying_screen.fill_slot_popup.background = popup_plane;//l;..olikkkk <--- Luna walked on my keyboard :3 
	drying_screen.initialized_planes.push_back( popup_plane );

}

void init_popup_foreground(  DryingScreen &drying_screen, ncplane *screen ) {

	DryingScreenLayout &layout = drying_screen.layout;
	Rect popup_weed_selection_subrect = build_weed_select_rect( layout );

	ncplane *weed_select_plane = build_ncplane( popup_weed_selection_subrect, "text rect", screen );

	UiInteractable button = construct_ui_interactable( { { 0,0 }, popup_weed_selection_subrect.size }, " ", true, [](){} ); 
	PopupInteractable popup_interactable = construct_popup_interactable( weed_select_plane, PopupComponentType::weed_select, popup_weed_selection_subrect, button );
	drying_screen.fill_slot_popup.interactable_components.push_back( popup_interactable );
	drying_screen.initialized_planes.push_back( popup_interactable.plane );

}

void init_popup( DryingScreen &drying_screen, ncplane *screen ) {

	init_popup_background( drying_screen, screen );
	init_popup_foreground( drying_screen, screen );

}

// ---- Drop-down setup ----
int find_farthest_rack_x( std::vector<RackSlot> &slots ) {
	int largest_x_val = 0;
	int previous_x_val = 0;

	for( auto &slot : slots ){

		previous_x_val = slot.component_rects.back().position.x; 

		if( previous_x_val > largest_x_val ) {
			largest_x_val = previous_x_val;
		}

	}

	return largest_x_val;
}
Rect build_drop_down_rect( DryingScreen &drying_screen, size_t index ) {

	DryingScreenLayout &layout = drying_screen.layout;

	int anchor_y = layout.popup.inventory_rect.position.y;

	Rect drop_down_rect = layout.popup.inventory_rect;
	DryingRack &current_rack = drying_screen.drying_racks.at(drying_screen.selected_rack);

	assert( !drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.empty()  && "drying slots vector at selected rack is empty" );
	assert( !drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.back().component_rects.empty() && " drying slot component rect vector is empty" );

	drop_down_rect.position.x = find_farthest_rack_x( current_rack.slots ) + layout.slot.background_rect.size.cols;

	drop_down_rect.position.y = anchor_y + ( static_cast<int>( index ) * ( layout.popup.inventory_rect.size.rows + layout.popup.inventory_slot_gap ) );

	return drop_down_rect;

}

DropDownItem build_drop_down_menu_item( DryingScreen &drying_screen, size_t index, ncplane *screen, Player &player ) {

	DryingScreenLayout &layout = drying_screen.layout;

	Rect drop_down_rect = build_drop_down_rect( drying_screen, index );

	ncplane* drop_down_plane = build_ncplane( drop_down_rect, "popup_inventory_rect", screen );

	std::string item_text = player.harvest_vector.at( index ).genetics.name;

	UiInteractable drop_down_listing_button = construct_ui_interactable( { {0,0}, layout.popup.inventory_rect.size }, "", true, [](){} );

	DropDownItem drop_down_item = construct_drop_down_item( drop_down_rect, drop_down_plane, item_text, index, drop_down_listing_button );

	drop_down_item.tier_buttons = construct_tier_display_buttons(  player.harvest_vector.at( index ).flowers, drop_down_rect, layout, screen );

	return drop_down_item;

}

void init_drop_down_menu( Player& player, DryingScreen &drying_screen, ncplane *screen ) {
	if ( !drying_screen.fill_slot_popup.drop_down_menu.planes.empty() ) {

		for ( ncplane* plane : drying_screen.fill_slot_popup.drop_down_menu.planes ) {
			ncplane_destroy( plane );
		}

	}
	DropDownMenu menu; 
	size_t player_harvest_size = player.harvest_vector.size();

	if ( !player.harvest_vector.empty() ) {

		for ( size_t i = 0; i < player_harvest_size; i++ ) {

			DropDownItem item = build_drop_down_menu_item( drying_screen, i, screen, player );
			menu.items.push_back( item );
			menu.planes.push_back( item.plane );

			for ( TierDisplayButton &tier_button : item.tier_buttons ) {
				menu.planes.push_back( tier_button.plane );
			}

		}

	}

	drying_screen.fill_slot_popup.drop_down_menu = menu;

}

// ---- on_click assignment helpers ----

DryingSlotSelection construct_drying_slot_selection( size_t parent_rack_index, size_t slot_index ) {

	DryingSlotSelection slot_selection = {
		.parent_rack_index = parent_rack_index,
		.slot_index = slot_index
	};

	return slot_selection;
};

void assign_drying_slot_selection( DryingScreen &drying_screen, DryingSlotSelection &selected_slot ) {
	drying_screen.selected_slot = selected_slot;
}

DryingSlotSelection build_slot_selection( DryingScreen &drying_screen, RackSlot &rack_slot ) {

	DryingSlotSelection selection = construct_drying_slot_selection( drying_screen.selected_rack, rack_slot.slot_index );
	return selection; 
}

// ---- Spinner setup ----

void register_spinner_planes( DryingScreen &drying_screen, AmountSpinner &spinner ) {

	drying_screen.initialized_planes.push_back( spinner.selected_text_display.plane );

	for (SpinnerButton &spinner_button : spinner.spinner_buttons ) {
		drying_screen.initialized_planes.push_back( spinner_button.plane );
	}

}

void init_spinner( DryingScreen &drying_screen, ncplane *screen ) {
	AmountSpinner &spinner = drying_screen.fill_slot_popup.amount_spinner;
	SpinnerLayout& spinner_layout = drying_screen.layout.popup.spinner_layout;

	build_spinner( spinner_layout, screen, spinner, drying_screen.layout.popup );
	register_spinner_planes( drying_screen, spinner );

}

void do_content_listing_on_click( DryingScreen &drying_screen, std::string strain_selection ){
	drying_screen.withdraw_menu_open = !drying_screen.withdraw_menu_open;
	drying_screen.withdraw_menu.needs_rebuild = true;
	drying_screen.withdraw_menu.strain_selection = strain_selection;
}

ContentSlot build_popup_content_slot( DryingScreen &drying_screen, size_t i ) {

	SlotContentsPopup &contents_popup = drying_screen.slot_contents_popup;
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );  

	ncplane *plane = contents_popup.display_planes.at( i );
	Rect &rect = contents_popup.display_rects.at( i );
	std::string name = contents_popup.item_names.at( i );
	std::vector<ncplane*> tier_planes;
	std::set tiers = build_flower_tiers_for_slot( selected_slot.contents, name );
	std::vector<UiInteractable> tier_buttons; 

	DryingContentsLayout &contents_layout = drying_screen.layout.contents;
	tier_buttons = build_tier_button_interactable( tiers, rect, contents_layout );
	//TODO: Loop tier_buttons and initalize on click functions 
	tier_planes = build_tier_planes( tier_buttons, drying_screen.root );

	UiInteractable button = {};
	button.enabled = true;
	button.on_click = [&drying_screen, name](){ do_content_listing_on_click( drying_screen, name ); };
	button.hitbox.size = rect.size;
	button.hitbox.position = {0,0};
	button.label = "";

	return construct_content_slot( plane, button, rect, tier_buttons, tier_planes, name, i );

};
void rebuild_slot_contents_popup( DryingScreen &drying_screen ) {
	
	SlotContentsPopup &contents_popup = drying_screen.slot_contents_popup;
	contents_popup.item_names.clear();
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );
	for( Flower &flower : selected_slot.contents ) {
		contents_popup.item_names.push_back( ( flower.name ) );
	}
	init_slot_contents( contents_popup, drying_screen.layout.contents, drying_screen.root);
	clear_content_slots( contents_popup.slots );

	for ( size_t i = 0; i < contents_popup.display_planes.size(); i++ ) {

		drying_screen.slot_contents_popup.slots.push_back( build_popup_content_slot( drying_screen, i ) );

	}

}
// ---- Screen init ----

void init_drying_screen( DryingScreen &drying_screen, ncplane *screen, Player &player ) {

	init_drying_slots( drying_screen, screen );
	init_popup( drying_screen, screen );
	init_drop_down_menu( player, drying_screen, screen );
	init_spinner( drying_screen, screen );
	init_withdraw_menu( drying_screen );

}

// ---- Drawing ----

void draw_drying_rack( DryingScreen &drying_screen ) {

	DryingRack &selected_rack = drying_screen.drying_racks.at( drying_screen.selected_rack );

	for ( size_t  i = 0; i < selected_rack.slots.size(); i++) {

		RackSlot &rack_slot = selected_rack.slots.at( i );

		for ( size_t j = 0; j < rack_slot.clickable_components.size(); j++ ) {

			switch( rack_slot.clickable_components.at( j ).type ) {

				case( background_panel ) : {
					ncplane_set_base( rack_slot.component_plane_ptrs.at( background_panel ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 0, 0 ) );
					break;
				}

				case( cover_panel ) : {
					if( drying_screen.selected_slot.slot_index == i && drying_screen.fill_slot_popup.show_slot_selection_marker ) {
						ncplane_set_base( rack_slot.component_plane_ptrs.at( cover_panel ), " ", 0, NCCHANNELS_INITIALIZER(255, 255, 255, 0, 255, 0) );
					} else {
						ncplane_set_base( rack_slot.component_plane_ptrs.at( cover_panel ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 0 ) );
					} 
					break;
				}

				case( total_component_slot_count ) : {
					break;
				}

			};

		}

	}

}

void draw_popup( DryingScreen &drying_screen ) {

	ncplane_set_base( drying_screen.fill_slot_popup.background, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 255 ) );
	ncplane_move_top( drying_screen.fill_slot_popup.background );

	for ( PopupInteractable &component : drying_screen.fill_slot_popup.interactable_components ) {

		ncplane_set_base( component.plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 0, 0 ) );
		ncplane_move_top( component.plane );


		if ( component.type == PopupComponentType::weed_select ) {

			std::string popup_text = "Add Weed";
			ncplane_set_channels(component.plane, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 0 ) );
			ncplane_putstr_yx( component.plane,  calculate_centered( component.rect.size.rows, 1 ),calculate_centered( component.rect.size.cols, static_cast<int>( popup_text.length() ) ), popup_text.c_str() );

		} 

	}

}

void clear_popup( DryingScreen &drying_screen ) {

	ncplane_erase( drying_screen.fill_slot_popup.background );
	ncplane_move_bottom( drying_screen.fill_slot_popup.background );

	for ( PopupInteractable &component : drying_screen.fill_slot_popup.interactable_components ) {
		ncplane_move_bottom( component.plane );
		ncplane_erase( component.plane );
	}

}

void draw_spinner(DryingScreen &drying_screen ) {

	DryingScreenLayout &layout = drying_screen.layout;
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );
	int amount_display_count = 0;
	AmountSpinner &spinner = drying_screen.fill_slot_popup.amount_spinner;

	draw_selected_item_label( spinner.selected_text_display.plane, spinner.selected_text_display.rect, spinner.selected_text_display.text );

	for ( auto& button : spinner.spinner_buttons ) {

		switch( button.button_type ){

			case( ButtonType::ticker ):{
				draw_ticker_button( button.plane, button.rect, button.text_display );
				break;
			}
			case( ButtonType::spinner_amount_display ):{

				if ( amount_display_count != 0 ) {
					draw_slot_inventory_count_display( button.plane, button.rect, spinner.selected_item.total_weight, layout );
				} else {
					draw_ticker_count_display( button.plane, button.rect, button.text_display, selected_slot );
				}

				amount_display_count ++;
				break;

			}
			case( ButtonType::item_display ):{
				break;
			}
			case( ButtonType::submit ):{
				draw_submit_button( button.plane, button.rect, button.text_display );
				break;
			}
			case( ButtonType::enum_max ):{
				break;
			}

		}

	}

}
/* calculates the weight of a specified strain taken as a string, within the currently selected drying slot */
float calculate_strain_weight( DryingScreen &drying_screen, std::string &strain_name ) {
	// this could be further modified to have the current rack & slot passed in the params rather than resolving it within the function body 
	// allowing for this function to be used in a wider context, being pointed at a rack & slot and calculating the amount of the specified strain within
	float slot_strain_total = 0.0f;

	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );

	for ( size_t i = 0; i < selected_slot.contents.size(); i++ ) {
		Flower &strain = selected_slot.contents.at( i ); 
		if ( strain.name == strain_name ) {
			float strain_weight = static_cast<float>( strain.quantity ) * strain.size;
			slot_strain_total += strain_weight;
		}
	}

	return slot_strain_total;
}
void draw_slot_contents( SlotContentsPopup &slot_contents_popup, DryingScreen &drying_screen ) {

	for ( size_t j = 0; j < slot_contents_popup.slots.size(); j++ ) {

		ContentSlot &content_row = slot_contents_popup.slots.at( j );
		Rect &display_rect = content_row.rect;
		ncplane *plane = content_row.display_plane;
		
		std::string slot_strain_total = float_to_string( calculate_strain_weight( drying_screen, content_row.item_name ) );

		std::string text = content_row.item_name + " | " + slot_strain_total + "g";

		ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255, 56, 57, 100 ) );
		ncplane_putstr_yx( plane, calculate_centered(display_rect.size.rows, 1), calculate_centered( display_rect.size.cols, static_cast<int>( text.length() ) ), text.c_str() );

		for ( size_t i = 0; i < content_row.tier_button_planes.size(); i++ ) {
			ncplane* &tier_plane = content_row.tier_button_planes.at(i); 
			UiInteractable tier_button = content_row.tier_buttons.at(i);

			ncplane_set_base( tier_plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 100, 50, 50 ) );
			ncplane_putstr_yx( tier_plane, calculate_centered( tier_button.hitbox.size.rows, 1), calculate_centered(tier_button.hitbox.size.cols, static_cast<int>(tier_button.label.length() ) ) , ("t" + tier_button.label).c_str() );

		}

	}

} 
void draw_drying_screen( DryingScreen &drying_screen ) {

	//draw rack slots
	draw_drying_rack( drying_screen );

	if ( drying_screen.fill_slot_popup_open ) {

		draw_popup( drying_screen );

		if ( drying_screen.fill_slot_popup.show_drop_down ) {

			draw_item_drop_down_menu( drying_screen.fill_slot_popup.drop_down_menu );

		}

		if ( drying_screen.slot_contents_popup_open ) {

			draw_slot_contents( drying_screen.slot_contents_popup, drying_screen );

		}

		//draw spinner 

		if ( drying_screen.fill_slot_popup.show_amount_spinner ) {

			draw_spinner( drying_screen );

		}

		if ( drying_screen.withdraw_menu_open ) {
			size_t count = 0;

			for ( ncplane* &plane : drying_screen.withdraw_menu.display_planes ) {
				Rect &rect = drying_screen.withdraw_menu.display_rects.at( count );
				WithdrawListing &listing = drying_screen.withdraw_menu.listings.at( count );

				ncplane_set_base( plane, "", 0, NCCHANNELS_INITIALIZER(255, 255, 255, 0, 255, 0) );
				std::string display_text = drying_screen.withdraw_menu.strain_selection + " tier " + std::to_string(listing.item_tier) + " | " + listing.display_weight;
				ncplane_putstr_yx( plane , calculate_centered(rect.size.rows, 1), calculate_centered(rect.size.cols, static_cast<int>( display_text.length() )), display_text.c_str());
				count ++;
			}

		}

	} else {
		clear_popup( drying_screen );
	}

}
// tick logic 
void dry_flowers_in_racks( DryingScreen &drying_screen ) {

	for(  DryingRack &rack :drying_screen.drying_racks ) {

		for ( RackSlot &slot : rack.slots ) {

			std::vector<Flower> &contents = slot.contents;

			if ( !contents.empty() ) {
				decrement_flower_weights(contents, rack.drying_rate); //TODO: put the drying rate in a config struct 
			}

		}

	}

}