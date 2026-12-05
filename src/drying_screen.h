#pragma once 
#include <ui_types.h>
#include <notcurses/notcurses.h>
#include <vector>

enum DryingRackComponentType : size_t {
	background_panel = 0,
	cover_panel = 1,
	total_component_slot_count = 2,
};
enum PopupComponentType : size_t {
	weed_select = 0,
	total_component_count = 1
};
struct DryingSlotLayout{
	int rack_starting_pos_y = 4;
	int rack_starting_pos_x = 75;
	int cover_rect_x_offset = 2;
	int cover_rect_y_offset = 1;
	int slot_gap = 1;
	int row_cap = 4;
	int column_cap = 4;
	Size cover_rect_size = {
		.rows = 5,
		.cols = 9
	};
	Size popup_rect_size = {
		.rows = 7,
		.cols = 60
	};

	Rect background_rect = {
		.position = {
			.y = 4 ,
			.x = 75
		},
		.size = {
			.rows = 7,
			.cols = 13
		}
	};

};
struct DryingPopupLayout{
	int selection_rect_y_offset = 2;
	int inventory_slot_gap = 1;
	int tier_button_gap = 1;
	Size selection_rect_size = {
		.rows = 3,
		.cols = 45
	};
	Rect dialog_background_rect = {
		.position = {
			.y = 15,
			.x = 10
		},
		.size = {
			.rows = 7,
			.cols = 70
		}
	};
	Rect inventory_rect = {
		.position = {
			.y = 4,
			.x = 0
		},
		.size = {
			.rows = 3,
			.cols = 40
		}
	};
	Size tier_display_size = {
		.rows = 3,
		.cols = 4
	};

};
struct DryingScreenLayout{
	DryingSlotLayout slot = {};
	DryingPopupLayout popup = {} ;
};
struct RackSlotClickableComponent{
	UiInteractable button;
	DryingRackComponentType type;
};
struct RackSlot{
	std::vector<Rect> component_rects = {};
	std::vector<ncplane*> component_plane_ptrs = {};
	std::vector<RackSlotClickableComponent> clickable_components = {};
};
struct TierDisplayButton{
	std::string text;
	Rect rect;
	ncplane* plane;
	UiInteractable button;
};
struct PopupInteractable{
	ncplane *plane;
	PopupComponentType type;
	Rect main_rect;
	UiInteractable button;
};
struct DropDownItem{
	Rect rect;
	ncplane *plane;
	std::string text;
	size_t index;
	UiInteractable button;
	std::vector<TierDisplayButton> tier_buttons;
};
struct DropDownMenu{
	std::vector<DropDownItem> drop_down_items = {};
	bool needs_refresh = false;
};
struct DryingPopup{
	ncplane *background;
	Rect rect;
	DropDownMenu drop_down;
	bool show_drop_down = true; 
	std::vector<PopupInteractable> interactable_components;
};
struct DryingRack{
	std::vector<RackSlot> slots = {};
	size_t drying_slots = 16;
};
struct DryingScreen{
	ncplane *root = nullptr;
	GameScreens key = GameScreens::drying;
	std::vector<DryingRack> drying_racks = {};
	DryingPopup drying_amount_popup = {};
	bool amount_popup_open = false;
	size_t selected_rack = 0;
	int drying_rack_count = 1;
	DryingScreenLayout layout = {};	
};

RackSlotClickableComponent build_drying_slot_component( DryingRackComponentType component_slot, DryingRack &drying_rack, std::string label , size_t rack_slot ) {

	RackSlotClickableComponent component; 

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
			RackSlot slot;
			drying_screen.drying_racks.at( j ).slots.push_back( slot );
		}

	}
	
}

void init_drying_screen_rects( std::vector<Rect> &rects, DryingScreenLayout layout, int y_offset, int x_offset, int slot_gap ) {

	Rect &background_rect = rects.at( background_panel );

	background_rect = layout.slot.background_rect;
	background_rect.position.y += y_offset;
	background_rect.position.x += x_offset + slot_gap;

	Rect &cover_rect = rects.at( cover_panel );

	cover_rect = {
		.position = background_rect.position,
		.size = layout.slot.cover_rect_size
	};	

	cover_rect.position.y += layout.slot.cover_rect_y_offset;
	cover_rect.position.x += layout.slot.cover_rect_x_offset;
}

void init_drying_screen_component_plane( Rect &rect, std::string label, ncplane *screen, std::vector<ncplane*> &component_plane_ptrs ) {
	struct ncplane_options component_rect_opts = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, label.c_str() );
	ncplane *component_rect_plane = ncplane_create( screen, &component_rect_opts );
	component_plane_ptrs.push_back( component_rect_plane );
}

TierDisplayButton construct_tier_button( std::string text, Rect rect, ncplane *plane, UiInteractable &button ) {
	
	TierDisplayButton tier_button = {
		.text = text,
		.rect = rect,
		.plane = plane,
		.button = button
	};

	return tier_button;

};

void init_tier_button( Flower &flower, DropDownItem &item, DryingScreenLayout &layout, int x_offset, ncplane* screen ) {

	std::string tier_text = "t" + std::to_string( flower.tier ); // * 

	Rect tier_rect = {
		.position = {
			.y = item.rect.position.y,
			.x = item.rect.position.x + item.rect.size.cols + x_offset + layout.popup.tier_button_gap
		},
		.size = layout.popup.tier_display_size
	};

	struct ncplane_options tier_button_plane_opts = build_ncplane_options( tier_rect.position.y, tier_rect.position.x, tier_rect.size.rows, tier_rect.size.cols, "tier_rect" );

	ncplane *plane = ncplane_create( screen, &tier_button_plane_opts );

	UiInteractable button = construct_ui_interactable( { {0,0}, layout.popup.tier_display_size }, "tier_label", true, [](){} );

	item.tier_buttons.push_back( construct_tier_button( tier_text, tier_rect, plane, button ) );

}

std::vector<TierDisplayButton> construct_tier_display_buttons( std::vector<Flower> &flowers,  Rect &item_rect, DryingScreenLayout &layout, ncplane *screen ) {

	std::vector<TierDisplayButton> tier_display_buttons;

	int x_offset = 0;

	for ( size_t i = 0; i < flowers.size(); i++ ) {

		Flower &flower = flowers.at( i );

		std::string tier_text = "t" + std::to_string( flower.tier ); // * 

		Rect tier_rect = {
			.position = {
				.y = item_rect.position.y,
				.x = item_rect.position.x + item_rect.size.cols + x_offset + layout.popup.tier_button_gap
			},
			.size = layout.popup.tier_display_size
		};

		struct ncplane_options tier_button_plane_opts = build_ncplane_options( tier_rect.position.y, tier_rect.position.x, tier_rect.size.rows, tier_rect.size.cols, "tier_rect" );

		ncplane *plane = ncplane_create( screen, &tier_button_plane_opts );

		UiInteractable button = construct_ui_interactable( { {0,0}, layout.popup.tier_display_size }, "tier_label", true, [](){} );

		tier_display_buttons.push_back( construct_tier_button( tier_text, tier_rect, plane, button ) );

		x_offset += layout.popup.tier_display_size.cols + layout.popup.tier_button_gap;

	}

	return tier_display_buttons;
}

DropDownItem construct_drop_down_item( Rect &rect, ncplane *plane, std::string text, size_t index, UiInteractable &button ) {
	
	DropDownItem item;

	item.rect = rect;
	item.plane = plane;
	item.text = text;
	item.index = index;
	item.button = button;

	return item;

}

void init_drop_down_menu( Player& player, DryingScreen &drying_screen, ncplane *screen ) {

	DropDownMenu menu; 
	DryingScreenLayout &layout = drying_screen.layout;
	
	int anchor_y = layout.popup.inventory_rect.position.y;

	for ( size_t i = 0; i < player.harvest_vector.size(); i++ ) {

		Rect drop_down_rect = layout.popup.inventory_rect;
		drop_down_rect.position.x = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.back().component_rects.front().position.x + layout.slot.background_rect.size.cols;
		drop_down_rect.position.y = anchor_y + ( static_cast<int>( i ) * ( layout.popup.inventory_rect.size.rows + layout.popup.inventory_slot_gap ) );
		struct ncplane_options drop_down_item_options = build_ncplane_options( drop_down_rect.position.y, drop_down_rect.position.x, drop_down_rect.size.rows, drop_down_rect.size.cols, "popup_inventory_rect" );
		ncplane* drop_down_plane = ncplane_create( screen, &drop_down_item_options );
		std::string item_text = player.harvest_vector.at( i ).genetics.name;
		UiInteractable drop_down_listing_button = construct_ui_interactable( { {0,0}, layout.popup.inventory_rect.size }, "", true, [](){} );

		DropDownItem drop_down_item = construct_drop_down_item( drop_down_rect, drop_down_plane, item_text, i, drop_down_listing_button );
		drop_down_item.tier_buttons = construct_tier_display_buttons(  player.harvest_vector.at( i ).flowers, drop_down_rect, layout, screen );

		// DropDownItem item;
		// item.index = i; 
		// item.text = player.harvest_vector.at( i ).genetics.name;
		// item.rect = layout.popup.inventory_rect;
		// //puts inv bars next to rightmost drying slot. 
		// item.rect.position.x = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.back().component_rects.front().position.x + layout.slot.background_rect.size.cols;
		// item.rect.position.y = anchor_y + ( static_cast<int>( i ) * ( layout.popup.inventory_rect.size.rows + layout.popup.inventory_slot_gap ) );
		// item.button = construct_ui_interactable( { {0,0}, layout.popup.inventory_rect.size }, "", true, [](){} );

		// make tier buttons next to inv bars 
		// int x_offset = 0;

		// for ( size_t j = 0; j < player.harvest_vector.at( i ).flowers.size(); j++ ) {
			
		// 	Flower &flower = player.harvest_vector.at( i ).flowers.at( j );

		// 	init_tier_button( flower, item, layout, x_offset, screen);

		// 	x_offset += layout.popup.tier_display_size.cols + layout.popup.tier_button_gap;

		// }
		menu.drop_down_items.push_back( drop_down_item );
	}

	// for ( DropDownItem &item : menu.drop_down_items ){
	// 	struct ncplane_options item_options = build_ncplane_options( item.rect.position.y, item.rect.position.x, item.rect.size.rows, item.rect.size.cols, "popup_inventory_rect" );
	// 	item.plane  = ncplane_create( screen, &item_options );
	// }
	drying_screen.drying_amount_popup.drop_down = menu;

}

void init_popup( DryingScreen &drying_screen, ncplane *screen, Player &player ) {

	DryingScreenLayout &layout = drying_screen.layout;
	// construct dialog popup

	Rect popup_rect = layout.popup.dialog_background_rect;

	std::string popup_text = "Select weed to be put in drying rack";

	Rect popup_weed_selection_subrect = {
		.position = {
			.y = popup_rect.position.y + layout.popup.selection_rect_y_offset,
			.x = popup_rect.position.x + calculate_centered_x( popup_rect.size.cols, layout.popup.selection_rect_size.cols )
		},
		.size = layout.popup.selection_rect_size
	};

	Rect popup_text_rect;
	popup_text_rect.size = { .rows = 1, .cols = static_cast<int>( popup_text.length() ) };
	popup_text_rect.position = { .y = popup_weed_selection_subrect.position.y, .x = popup_weed_selection_subrect.position.x + calculate_centered_x( popup_weed_selection_subrect.size.cols, popup_text_rect.size.cols ) };

	struct ncplane_options popup_plane_options = build_ncplane_options( popup_rect.position.y, popup_rect.position.x, popup_rect.size.rows, popup_rect.size.cols, "drying amount dialog" );
	ncplane *popup_plane = ncplane_create( screen , &popup_plane_options );
	drying_screen.drying_amount_popup.background = popup_plane;//l;..olikkkk <--- Luna walked on my keyboard :3 
	drying_screen.drying_amount_popup.rect = popup_rect;

	struct ncplane_options weed_select_subrect_options = build_ncplane_options( popup_weed_selection_subrect.position.y, popup_weed_selection_subrect.position.x, popup_weed_selection_subrect.size.rows, popup_weed_selection_subrect.size.cols, "text rect" );
	ncplane *weed_select_plane = ncplane_create( screen, &weed_select_subrect_options );

	PopupInteractable weed_select_box;
	weed_select_box.plane = weed_select_plane;
	weed_select_box.type = PopupComponentType::weed_select;
	weed_select_box.main_rect = popup_weed_selection_subrect;
	weed_select_box.button.enabled = true;
	weed_select_box.button.hitbox = popup_weed_selection_subrect;
	weed_select_box.button.label = " ";
	weed_select_box.button.on_click = [](){};

	drying_screen.drying_amount_popup.interactable_components.push_back( weed_select_box );

	// Setup player inventory display

init_drop_down_menu( player, drying_screen, screen );

}

void init_drying_screen( DryingScreen &drying_screen, ncplane *screen, Player &player ) {

	DryingScreenLayout &layout = drying_screen.layout;
	// init slot 
	init_drying_slots( drying_screen );

	int x_offset = 0;
	int y_offset = 0;
	int slot_gap = layout.slot.slot_gap;

	// init drying racks
	for ( int i = 0; i < drying_screen.drying_rack_count; i++ ) {
		DryingRack rack; 
		drying_screen.drying_racks.push_back( rack );
	}
	// fill slot data
	for ( size_t i = 0; i < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.size(); i++ ){

		// place slots horizontally with space until row cap, return to starting x and continues at a lower y when row cap reached  
		if ( i != 0 && i % layout.slot.column_cap == 0 ) {  // this may need to be OR instead of AND
			x_offset = 0;
			slot_gap = 1;
			y_offset += layout.slot.background_rect.size.rows + slot_gap;
		}

		std::vector<Rect> &rects = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects;

		rects.resize( total_component_slot_count );

		// Declare & position rects
		init_drying_screen_rects( rects, layout, y_offset, x_offset, slot_gap );

		x_offset += layout.slot.background_rect.size.cols;
		slot_gap += 1;

		// init planes & assign
		for ( size_t j = 0; j < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects.size(); j++ ) {
			init_drying_screen_component_plane( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_rects.at( j ), "component_rect_of_drying_rack", screen, drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs );
		}

		// construct button_components 
		for ( size_t k = 0; k < total_component_slot_count; k++ ) {
			drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).clickable_components.push_back( build_drying_slot_component( static_cast<DryingRackComponentType>(k), drying_screen.drying_racks.at( drying_screen.selected_rack ), " ", i ) );
		}

	}
	init_popup( drying_screen, screen, player );

}

void draw_drying_rack( DryingScreen &drying_screen ) {
	
	for ( size_t  i = 0; i < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.size(); i++) {

		for ( size_t j = 0; j < drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).clickable_components.size(); j++ ) {

			switch( drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( i ).clickable_components.at( j ).type ) {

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
}
void draw_popup( DryingScreen &drying_screen ) {

	ncplane_set_base( drying_screen.drying_amount_popup.background, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 255 ) );
	ncplane_move_top( drying_screen.drying_amount_popup.background );

	for( PopupInteractable &component : drying_screen.drying_amount_popup.interactable_components ) {
		ncplane_set_base( component.plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 0, 0 ) );
		ncplane_move_top( component.plane );
		std::string popup_text = "Add Weed";
		if( component.type == PopupComponentType::weed_select ) {
			ncplane_set_channels(component.plane, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 0, 0 ) );
			ncplane_putstr_yx( component.plane,  calculate_centered_x( component.main_rect.size.rows, 1 ),calculate_centered_x( component.main_rect.size.cols, static_cast<int>( popup_text.length() ) ), popup_text.c_str() );
		}
	}
}

void clear_popup( DryingScreen &drying_screen ) {

	ncplane_erase( drying_screen.drying_amount_popup.background );
	ncplane_move_bottom( drying_screen.drying_amount_popup.background );

	for( PopupInteractable &component : drying_screen.drying_amount_popup.interactable_components ) {
		ncplane_move_bottom( component.plane );
		ncplane_erase( component.plane );
	}

}

void draw_drying_screen( DryingScreen &drying_screen ) {
	//draw rack slots
	draw_drying_rack( drying_screen );
	if ( drying_screen.amount_popup_open ) {

		draw_popup( drying_screen );

		if ( drying_screen.drying_amount_popup.show_drop_down ) {

			for ( DropDownItem &item : drying_screen.drying_amount_popup.drop_down.drop_down_items ) {
				ncplane_set_base( item.plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255,0,200,0 ) );
				int text_len = static_cast<int>( item.text.length() );
				ncplane_putstr_yx( item.plane, calculate_centered_x( item.rect.size.rows, 1 ), calculate_centered_x( item.rect.size.cols, text_len ), item.text.c_str() );
				for ( TierDisplayButton &tier_button : item.tier_buttons ) {
					ncplane_set_base( tier_button.plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255 ,242, 252, 56 ) );
				}
			}

		}

	} else {
		clear_popup( drying_screen );
	}

}