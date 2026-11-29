#pragma once 
#include <ui_types.h>
#include <notcurses/notcurses.h>
#include <vector>

enum DryingRackComponentType : size_t {
	background_panel = 0,
	cover_panel = 1,
	total_component_slot_count = 2,
};

struct DryingSlotLayout{
	int starting_pos_y = 4;
	int starting_pos_x = 75;
	int cover_rect_x_offset = 2;
	int cover_rect_y_offset = 1;
	int slot_gap = 1;
	int row_cap = 4;
	int column_cap = 4;
	
	Size background_rect_size = {
		.rows = 7,
		.cols = 13
	};
	Size cover_rect_size = {
		.rows = 5,
		.cols = 9
	};
	
};
struct DryingScreenLayout{
	DryingSlotLayout drying_slot = {};
};
struct DryingSlotButtonComponent{
	UiInteractable button;
	DryingRackComponentType type;	
};
struct DryingSlot{
	std::vector<Rect> component_rects = {};
	std::vector<ncplane*> component_plane_ptrs = {};
	std::vector<DryingSlotButtonComponent> button_components = {};
};
struct DryingInteractionBox{
	ncplane *background;
};
struct DryingRack{
	std::vector<DryingSlot> slots = {};
	size_t drying_slots = 16;
};
struct DryingScreen{
	ncplane *root = nullptr;
	GameScreens key = GameScreens::drying;
	std::vector<DryingRack> drying_racks = {};
	DryingInteractionBox drying_amount_popup = {};
	bool amount_popup_open = false;
	size_t selected_rack = 0;
	int drying_rack_count = 1;
	DryingScreenLayout layout = {};	
};

DryingSlotButtonComponent build_drying_slot_component( DryingRackComponentType component_slot, DryingRack &drying_rack, std::string label , size_t rack_slot ) {

	DryingSlotButtonComponent component; 

	component.type = component_slot;
	component.button.enabled = true;
	component.button.hitbox = { {0,0}, drying_rack.slots.at( rack_slot ).component_rects.at( component_slot ).size };
	component.button.label = label;
	component.button.on_click = [](){};

	return component;
}

void init_drying_slots( DryingScreen &drying_screen ) {

	for( int j = 0; j < drying_screen.drying_rack_count; j++ ) {
		DryingRack rack;
		drying_screen.drying_racks.push_back( rack );
		for ( size_t i = 0; i < drying_screen.drying_racks.at( j ).drying_slots; i++ ) {
			DryingSlot slot;
			drying_screen.drying_racks.at( j ).slots.push_back( slot );
		}

	}
	
}

void init_drying_screen_rects( std::vector<Rect> &rects, DryingScreenLayout layout, int y_offset, int x_offset, int slot_gap ) {

	Rect &background_rect = rects.at( background_panel );

	background_rect = {
		.position = {
			.y = layout.drying_slot.starting_pos_y + y_offset ,
			.x = layout.drying_slot.starting_pos_x + x_offset + slot_gap
		},
		.size = layout.drying_slot.background_rect_size
	};

	Rect &cover_rect = rects.at( cover_panel );

	cover_rect = {
		.position = {
			.y = background_rect.position.y + layout.drying_slot.cover_rect_y_offset, 
			.x = background_rect.position.x + layout.drying_slot.cover_rect_x_offset  
		},
		.size = layout.drying_slot.cover_rect_size
	};	

}

void init_drying_screen_component_plane( Rect &rect, std::string label, ncplane *screen, std::vector<ncplane*> &component_plane_ptrs ) {
	struct ncplane_options component_rect_opts = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, label.c_str() );
	ncplane *component_rect_plane = ncplane_create( screen, &component_rect_opts );
	component_plane_ptrs.push_back( component_rect_plane );
}

void init_drying_screen( DryingScreen &drying_screen, ncplane *screen ) {
	// init slot 
	init_drying_slots( drying_screen );

	DryingScreenLayout &layout = drying_screen.layout;
	int x_offset = 0;
	int y_offset = 0;
	int slot_gap = layout.drying_slot.slot_gap;

	// init drying racks
	for ( int i = 0; i < drying_screen.drying_rack_count; i++ ) {
		DryingRack rack; 
		drying_screen.drying_racks.push_back( rack );
	}
	// fill slot data
	for ( size_t i = 0; i < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.size(); i++ ){
		// place slots horizontally with space until row cap, return to starting x and continues at a lower y when row cap reached  
		if ( i != 0 && i % layout.drying_slot.column_cap == 0 ) { 
			x_offset = 0;
			slot_gap = 1;
			y_offset += layout.drying_slot.background_rect_size.rows + slot_gap;
		}
		std::vector<Rect> &rects = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects;

		rects.resize( total_component_slot_count );

		// Declare & position rects
		init_drying_screen_rects( rects, layout, y_offset, x_offset, slot_gap );

		x_offset += layout.drying_slot.background_rect_size.cols;
		slot_gap += 1;

		// init planes & assign
		for ( size_t j = 0; j < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects.size(); j++ ) {
			init_drying_screen_component_plane( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects.at( j ), "component_rect_of_drying_rack", screen, drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs );
		}

		// construct button_components 
		for ( size_t k = 0; k < total_component_slot_count; k++ ) {
			drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).button_components.push_back( build_drying_slot_component( static_cast<DryingRackComponentType>(k), drying_screen.drying_racks.at( drying_screen.selected_rack ), " ", i ) );
		}

		// construct dialog popup
		Rect popup_rect = {
			.position = {
				.y = 15,
				.x = 35
			}, 
			.size = {
				.rows = 6,
				.cols = 30
			}
		};

		struct ncplane_options popup_plane_options = build_ncplane_options( popup_rect.position.y, popup_rect.position.x, popup_rect.size.rows, popup_rect.size.cols, "drying amount dialog" );

		ncplane *popup_plane = ncplane_create( screen , &popup_plane_options );

		drying_screen.drying_amount_popup.background = popup_plane;
	}

}

void draw_drying_screen( DryingScreen &drying_screen ) {
	//draw rack slots
	for ( size_t  i = 0; i < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.size(); i++) {

		for ( size_t j = 0; j < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).button_components.size(); j++ ) {

			switch( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).button_components.at( j ).type ) {

				case( background_panel ) : {
					ncplane_set_base( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs.at( background_panel ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 0, 0 ) );
					break;
				}

				case( cover_panel ) : {
					ncplane_set_base( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs.at( cover_panel ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 0 ) );
					break;
				}

				case( total_component_slot_count ) : {
					break;
				}

			};

		}

	}

	if ( drying_screen.amount_popup_open ) {
		ncplane_set_base( drying_screen.drying_amount_popup.background, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 255 ) );
		ncplane_move_top( drying_screen.drying_amount_popup.background );
	} else {
		ncplane_erase( drying_screen.drying_amount_popup.background );
		ncplane_move_bottom( drying_screen.drying_amount_popup.background );
	}

}