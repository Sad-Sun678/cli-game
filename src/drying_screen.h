#pragma once 
#include <ui_types.h>
#include <notcurses/notcurses.h>
#include <vector>
#include <cassert>

// ---- Types: component enums ----

enum DryingRackComponentType : size_t {
	background_panel = 0,
	cover_panel = 1,
	total_component_slot_count = 2,
};
enum PopupComponentType : size_t {
	weed_select = 0,
	total_component_count = 1
};

// ---- Types: layout ----

struct DryingSlotLayout{
	int rack_starting_pos_y = 4;
	int rack_starting_pos_x = 75;
	int cover_rect_x_offset = 2;
	int cover_rect_y_offset = 1;
	int slot_gap = 1;
	int row_cap = 4;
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
struct SpinnerText{
	std::string increment = "+";
	std::string decrement = "-";
	std::string display_preamble = "Have: ";
	std::string unit_text = "g";

};

struct SpinnerLayout{
	SpinnerText text = {};
	int ticker_count = 2;
	int display_count = 2;
	Rect ticker_rect = {
		.position = {
			.y = 0,
			.x = 40
		},
		.size = {
			.rows = 3,
			.cols = 5
		}
	};
	Size amount_display_size = {
		.rows = 3,
		.cols = 15
	};

};

struct DryingPopupLayout{
	int selection_rect_y_offset = 2;
	int inventory_slot_gap = 1;
	int tier_button_gap = 1;
	int submit_button_rows = 3;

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
	SpinnerLayout spinner_layout = {};
};
struct DryingContentsLayout{
	// CellPosition item_dislay_start_pos = {
	// 	.y = 5,
	// 	.x = 10
	// };
	// Size item_display_size = {
	// 	.rows = 1,
	// 	.cols = 25
	// };
	Rect content_display_anchor = {
		.position = {
			.y = 5,
			.x = 10
		},
		.size = {
			.rows = 1,
			.cols = 25
		}
	};

};
struct DryingScreenLayout{
	DryingSlotLayout slot = {};
	DryingPopupLayout popup = {};
	DryingContentsLayout contents = {};
};

// ---- Types: rack ----

struct RackSlotClickableComponent{
	UiInteractable button;
	DryingRackComponentType type;
};
struct RackSlot{
	std::vector<Rect> component_rects = {};
	std::vector<ncplane*> component_plane_ptrs = {};
	std::vector<RackSlotClickableComponent> clickable_components = {};
	float max_weight = 125.0f; 
	std::vector<Flower> contents = {};
	size_t parent_rack_index = 0;
	size_t slot_index = 0;
};
struct DryingRack{
	std::vector<RackSlot> slots = {};
	size_t slot_count = 1;
};

// ---- Types: popup and drop-down ----

struct PopupInteractable{
	ncplane *plane;
	PopupComponentType type;
	Rect rect;
	UiInteractable button;
};
struct TierDisplayButton{
	size_t index;
	std::string text;
	Rect rect;
	ncplane* plane;
	UiInteractable button;
};
struct DropDownItem{
	Rect rect;
	ncplane *plane;
	std::string text;
	size_t index;
	UiInteractable button;
	std::vector<TierDisplayButton> tier_buttons;
	bool show_tier_buttons = false;
};
struct DropDownMenu{
	std::vector<DropDownItem> items = {};
	std::vector<ncplane*> planes = {};
	bool needs_refresh = false;
};
enum ButtonType : size_t {
	ticker,
	spinner_amount_display,
	item_display,
	submit,
	enum_max
};
struct SpinnerButton{
	Rect rect;
	ncplane *plane;
	std::string text_display;
	ButtonType button_type = ButtonType::ticker;
	UiInteractable button;
};
struct TextDisplay {
	Rect rect;
	ncplane *plane;
	std::string text;
}; 
struct SelectedItem{
	size_t inventory_index  = 0;
	size_t tier_index = 0;
	float total_weight = 0;
	float single_item_weight = 0;
};
struct AmountSpinner{
	int amount = 0;
	float total_weight = 0;
	size_t ticker_display_index = 0;
	Rect rect;
	TextDisplay selected_text_display;
	std::vector<SpinnerButton> spinner_buttons;
	SelectedItem selected_item;
	bool needs_rebuild = false;
};
struct DryingPopup{
	ncplane *background;
	DropDownMenu drop_down_menu;
	AmountSpinner amount_spinner;
	bool show_drop_down = false;
	bool show_amount_spinner = false; 
	std::vector<PopupInteractable> interactable_components;
};
struct DryingSlotSelection{
	size_t parent_rack_index = 0;
	size_t slot_index = 0;
	int tier = 0;
};
struct SlotContentsPopup{
	std::vector<ncplane*> display_planes = {};
	std::vector<Rect> display_rects = {};
	std::vector<UiInteractable> display_buttons = {};
	std::vector<std::string> item_names = {};
	bool needs_rebuild = true;

};
// ---- Types: screen ----

struct DryingScreen{
	ncplane *root = nullptr;
	GameScreens key = GameScreens::drying;
	std::vector<DryingRack> drying_racks = {};
	DryingPopup fill_slot_popup = {};
	SlotContentsPopup slot_contents_popup = {};
	bool fill_slot_popup_open = false;
	bool slot_contents_popup_open = false;
	bool needs_refresh = false;
	size_t selected_rack = 0;
	int drying_rack_count = 1;
	DryingScreenLayout layout = {};	
	DryingSlotSelection selected_slot = {};
	std::vector<ncplane*> initialized_planes = {};
};

// ---- Rack setup ----

/* fills drying rack vector with slots based off initialized drying screen rack count and slot counts */
void fill_drying_slots( DryingScreen &drying_screen ) {

	for ( int j = 0; j < drying_screen.drying_rack_count; j++ ) {

		DryingRack rack;
		drying_screen.drying_racks.push_back( rack );
		
		for ( size_t i = 0; i < drying_screen.drying_racks.at( j ).slot_count; i++ ) {

			RackSlot slot;
			drying_screen.drying_racks.at( j ).slots.push_back( slot );

		}

	}

}

RackSlotClickableComponent build_drying_slot_component( DryingRackComponentType component_slot, DryingRack &drying_rack, std::string label , size_t rack_slot ) {

	RackSlotClickableComponent component; 

	component.type = component_slot;
	component.button.enabled = true;
	component.button.hitbox = { {0,0}, drying_rack.slots.at( rack_slot ).component_rects.at( component_slot ).size };
	component.button.label = label;
	component.button.on_click = [](){};

	return component;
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

	ncplane *component_rect_plane = build_ncplane( rect, label, screen );
	component_plane_ptrs.push_back( component_rect_plane );

}

bool reached_column_cap( int row_cap, size_t index ) {

	return index % row_cap == 0;

}

/* place slots horizontally with space until row cap, return to starting x and continues placment at a lower y level, w starting x pos when row cap reached  */
void calculate_drying_slot_offsets( CellPosition &offset, int &slot_gap, size_t index, DryingScreenLayout &layout ) {

	if ( index != 0 && reached_column_cap( layout.slot.row_cap, index ) ) {

		offset.x = 0;
		slot_gap = 1;
		offset.y += layout.slot.background_rect.size.rows + slot_gap;

	}

	if ( ! reached_column_cap( layout.slot.row_cap, index ) ) {

		offset.x += layout.slot.background_rect.size.cols;

	} 
	
	slot_gap += 1;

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

TierDisplayButton construct_tier_button( std::string text, Rect rect, ncplane *plane, UiInteractable &button, size_t index ) {
	
	TierDisplayButton tier_button = {
		.index = index,
		.text = text,
		.rect = rect,
		.plane = plane,
		.button = button
	};

	return tier_button;

};

std::vector<TierDisplayButton> construct_tier_display_buttons( std::vector<Flower> &flowers,  Rect &item_rect, DryingScreenLayout &layout, ncplane *screen ) {

	std::vector<TierDisplayButton> tier_display_buttons;

	int x_offset = 0;
	
	for ( size_t i = 0; i < flowers.size(); i++ ) {
		
		Flower &flower = flowers.at( i );

		std::string tier_text = "t" + std::to_string( flower.tier ); 

		Rect tier_rect = {
			.position = {
				.y = item_rect.position.y,
				.x = item_rect.position.x + item_rect.size.cols + x_offset + layout.popup.tier_button_gap
			},
			.size = layout.popup.tier_display_size
		};

		ncplane *plane = build_ncplane( tier_rect, "tier_rect", screen );

		UiInteractable button = construct_ui_interactable( { {0,0}, layout.popup.tier_display_size }, "tier_label", true, [](){} );

		tier_display_buttons.push_back( construct_tier_button( tier_text, tier_rect, plane, button , i ) );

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

Rect build_drop_down_rect( DryingScreen &drying_screen, size_t index ) {

	DryingScreenLayout &layout = drying_screen.layout;

	int anchor_y = layout.popup.inventory_rect.position.y;

	Rect drop_down_rect = layout.popup.inventory_rect;

	assert( !drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.empty()  && "drying slots vector at selected rack is empty" );
	assert( !drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.back().component_rects.empty() && " drying slot component rect vector is empty" );

	drop_down_rect.position.x = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.back().component_rects.front().position.x + layout.slot.background_rect.size.cols;
	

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


// ---- Screen init ----

SpinnerButton construct_spinner_button( ButtonType button_type, ncplane* plane, Rect &rect, std::string text, UiInteractable interactable ) {
	
	SpinnerButton button = {
		.rect = rect,
		.plane = plane,
		.text_display = text,
		.button_type = button_type,
		.button = interactable
	};

	return button;

}

std::vector<SpinnerButton> build_ticker_buttons( SpinnerLayout &spinner_layout, ncplane *screen ) {

	std::vector<SpinnerButton> buttons;

	for ( int j = 0; j < spinner_layout.ticker_count ; j++ ) {

		Rect ticker_rect = spinner_layout.ticker_rect;
		std::string ticker_text = spinner_layout.text.decrement;

		if ( j != 0 ) {
			ticker_rect.position.x += ticker_rect.size.cols + spinner_layout.amount_display_size.cols;
			ticker_text = spinner_layout.text.increment;
		} 

		ncplane *spinner_button_plane = build_ncplane( ticker_rect, "spinner_ticker_component", screen );
		UiInteractable spinner_interactable = construct_ui_interactable( { {0,0}, { ticker_rect.size.rows, ticker_rect.size.cols } } , " ", true, [](){} );
		buttons.push_back( construct_spinner_button( ButtonType::ticker, spinner_button_plane, ticker_rect, ticker_text, spinner_interactable ) );

	}

	return buttons;

}

std::vector<SpinnerButton> build_amount_displays( Rect &decrement_ticker_rect, SpinnerLayout &spinner_layout, ncplane *screen ) {

	std::vector<SpinnerButton> buttons;

	Rect display_rect;

	for( int l = 0; l < spinner_layout.display_count; l++ ) {

		display_rect = {

			.position = {
				.y = decrement_ticker_rect.position.y,
				.x = decrement_ticker_rect.position.x + decrement_ticker_rect.size.cols
			},

			.size = spinner_layout.amount_display_size

		};

		if ( l != 0 ) {

			display_rect = {

				.position = {
					.y = decrement_ticker_rect.position.y + decrement_ticker_rect.size.rows,
					.x = decrement_ticker_rect.position.x
				},

				.size = {
					.rows = spinner_layout.amount_display_size.rows - 2,
					.cols = spinner_layout.amount_display_size.cols + (decrement_ticker_rect.size.cols * 2)
				}

			};

		}

		ncplane *amount_plane = build_ncplane( display_rect, "spinner_amount_component", screen );
		UiInteractable amount_interactable = construct_ui_interactable( { { 0,0 },{ display_rect.size.rows, display_rect.size.cols } }, "", true, [](){} );
		buttons.push_back( construct_spinner_button( ButtonType::spinner_amount_display, amount_plane, display_rect, "0", amount_interactable) );

	}

	return buttons;

}

TextDisplay construct_text_display( Rect rect, ncplane *plane, std::string text ) {
	
	TextDisplay text_display = {
		.rect = rect,
		.plane = plane,
		.text = text
	};

	return text_display;

};
void build_spinner( SpinnerLayout spinner_layout, ncplane *screen, AmountSpinner &spinner, DryingPopupLayout popup_layout ) {

	for ( size_t i = 0; i < ButtonType::enum_max; i++ ) {

		SpinnerButton spinner_button;

		spinner_button.button_type = static_cast<ButtonType>( i );

		switch( spinner_button.button_type ) {

			case( ButtonType::ticker ):{

				std::vector<SpinnerButton> ticker_buttons = build_ticker_buttons( spinner_layout, screen );

				for ( SpinnerButton &button : ticker_buttons ) {
					spinner.spinner_buttons.push_back( button );
				}

				break;
			}

			case( ButtonType::spinner_amount_display ):{
				
				size_t spinner_button_vec_size = spinner.spinner_buttons.size();

				for ( size_t k = 0; k < spinner_button_vec_size; k++ ) {

					SpinnerButton element = spinner.spinner_buttons.at( k );

					if ( element.button_type == ButtonType::ticker && element.text_display == spinner_layout.text.decrement ) {
						
						std::vector<SpinnerButton> amount_displays = build_amount_displays( element.rect, spinner_layout, screen );
						
						for ( SpinnerButton &display : amount_displays ) {
							spinner.spinner_buttons.push_back( display );
						}

						spinner.ticker_display_index = i + 1;

					}

				}

				break;

			}

			case( ButtonType::item_display ):{

				auto upper_amount_display = spinner.spinner_buttons[ spinner.spinner_buttons.size() - 2 ];

				assert( upper_amount_display.button_type == ButtonType::spinner_amount_display && "Item being positioned against must be an amount display" );

				Rect display_rect = {
					.position = upper_amount_display.rect.position,
					.size = {
						.rows = 1,
						.cols = upper_amount_display.rect.size.cols
					}
				};

				ncplane* display_plane = build_ncplane( display_rect, "selected_amount_display", screen );

				TextDisplay text_display = construct_text_display( display_rect, display_plane, " " );

				spinner.selected_text_display = text_display;

				break;
			}

			case( ButtonType::submit ):{
				
				SpinnerButton lower_display;
				SpinnerButton submit_button; 

				for( SpinnerButton component : spinner.spinner_buttons ) {
					
					if ( component.button_type == ButtonType::spinner_amount_display )
					{
						lower_display = component;
					}

				}

				Rect submit_rect = {

					.position = {
						.y = lower_display.rect.position.y + lower_display.rect.size.rows,
						.x = lower_display.rect.position.x
					},
					.size = {
						.rows = popup_layout.submit_button_rows,
						.cols = lower_display.rect.size.cols
					}

				};

				ncplane *submit_plane = build_ncplane( submit_rect, "submit_plane", screen );

				submit_button.button_type = ButtonType::submit;
				submit_button.plane = submit_plane;
				submit_button.text_display = "submit";
				submit_button.button = construct_ui_interactable( { {0,0},submit_rect.size}, "", true, [](){} );
				submit_button.rect = submit_rect;
				spinner.spinner_buttons.push_back( submit_button );
				

			}

			case( ButtonType::enum_max ):{
				break;
			}

		}

	}
}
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
void init_drying_screen( DryingScreen &drying_screen, ncplane *screen, Player &player ) {

	init_drying_slots( drying_screen, screen );
	init_popup( drying_screen, screen );
	init_drop_down_menu( player, drying_screen, screen );
	init_spinner( drying_screen, screen );

}

std::vector<std::string> build_unique_names( std::vector<std::string> item_names ) {

	std::unordered_set<std::string> unique_names = {};

	for ( std::string name : item_names ) {
		unique_names.insert( name );
	}

	item_names = {};
	
	for( std::string unique : unique_names ) {
		item_names.push_back( unique );
	}

	return item_names;

}

std::vector<ncplane*> construct_planes_from_rects( std::vector<Rect> rects, std::string plane_name, ncplane *screen ) {

	std::vector<ncplane*> planes = {};

	for ( Rect rect : rects ) {
		planes.push_back( build_ncplane( rect, plane_name, screen ) );
	}

	return planes;

};

std::vector<Rect> build_content_display_rects( size_t name_vec_size, Rect content_anchor ) {

	std::vector<Rect> positioned_rects = {};

	CellPosition offsets = { 0,0 };

	for ( size_t i = 0; i < name_vec_size; i++ ) {

		Rect display_rect = {
			.position = {
				.y = content_anchor.position.y + offsets.y,
				.x = content_anchor.position.x
			},

			.size = content_anchor.size
		};

		positioned_rects.push_back( display_rect );

		offsets.y += content_anchor.size.rows; 

	}

	return positioned_rects;
}
void init_slot_contents( SlotContentsPopup &slot_contents, DryingContentsLayout layout, ncplane *screen ) {

	slot_contents.display_planes = {};
	slot_contents.display_rects = {};
	slot_contents.item_names = build_unique_names( slot_contents.item_names );

	slot_contents.display_rects = build_content_display_rects( slot_contents.item_names.size(), layout.content_display_anchor );
	slot_contents.display_planes = construct_planes_from_rects( slot_contents.display_rects, "content_display_listing", screen );
	slot_contents.needs_rebuild = false;

}
// ---- Drawing ----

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

float calculate_slot_current_weight( RackSlot &slot ) {

	float slot_weight = 0;

	for ( Flower &flower : slot.contents ) {
		slot_weight += static_cast<float>( flower.quantity ) * flower.size;
	}

	return slot_weight;
}

void draw_item_drop_down_menu( DropDownMenu &drop_down_menu ) {

	for ( DropDownItem &item : drop_down_menu.items ) {

		ncplane_set_base( item.plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255,0,200,0 ) );
		int text_len = static_cast<int>( item.text.length() );
		ncplane_putstr_yx( item.plane, calculate_centered( item.rect.size.rows, 1 ), calculate_centered( item.rect.size.cols, text_len ), item.text.c_str() );

		if( item.show_tier_buttons ) {

			for ( TierDisplayButton &tier_button : item.tier_buttons ) {

				ncplane_set_base( tier_button.plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255 ,242, 252, 56 ) );
				ncplane_putstr_yx( tier_button.plane, calculate_centered( tier_button.rect.size.rows, 1 ), calculate_centered( tier_button.rect.size.cols, static_cast<int>( tier_button.text.length() )  ), tier_button.text.c_str() );

			}

		}

	}

}
void draw_slot_contents( SlotContentsPopup &slot_contents_popup ) {

	std::vector<ncplane*> &planes = slot_contents_popup.display_planes;

	for ( size_t j = 0; j < slot_contents_popup.display_planes.size(); j++ ) {

		Rect &display_rect = slot_contents_popup.display_rects.at( j );
		std::string text = slot_contents_popup.item_names.at( j );
		ncplane *plane = planes.at( j );

		ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255, 56, 57, 100 ) );
		ncplane_putstr_yx( plane, calculate_centered(display_rect.size.rows, 1), calculate_centered( display_rect.size.cols, static_cast<int>( text.length() ) ), text.c_str() );
	}

}

void draw_ticker_button( ncplane *plane, Rect rect, std::string text_display ) {
	ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255, 150,150,150 ) );
	ncplane_putstr_yx( plane, calculate_centered( rect.size.rows, 1 ), calculate_centered( rect.size.cols , static_cast<int>( text_display.length() ) ), text_display.c_str() );
}

void draw_ticker_count_display( ncplane *plane, Rect rect, std::string text_display, RackSlot &selected_slot ) {

	ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 150, 0, 150 ) );
	std::string slot_capacity = float_to_string( selected_slot.max_weight - calculate_slot_current_weight( selected_slot ) );
	std::string display_text = text_display + " /" + slot_capacity;
	ncplane_putstr_yx( plane, calculate_centered( rect.size.rows, 1 ), calculate_centered( rect.size.cols, static_cast<int>( display_text.length() ) ), display_text.c_str() );

}
void draw_slot_inventory_count_display( ncplane *plane, Rect rect, float selected_item_total_weight, DryingScreenLayout layout ) {
	ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 120, 120, 200 ) );
	std::string text = layout.popup.spinner_layout.text.display_preamble + float_to_string( selected_item_total_weight ) + layout.popup.spinner_layout.text.unit_text;
	ncplane_putstr_yx( plane, calculate_centered( rect.size.rows, 1 ), calculate_centered( rect.size.cols, static_cast<int>( text.length() ) ),  text.c_str() );
}
void draw_submit_button( ncplane *button_plane, Rect rect, std::string text_display ) {
	ncplane_set_base( button_plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 150, 0, 150 ) );
	ncplane_putstr_yx( button_plane, calculate_centered( rect.size.rows, 1 ), calculate_centered( rect.size.cols, static_cast<int>(text_display.length() ) ), text_display.c_str() );
}
void draw_selected_item_label( ncplane *text_display_plane, Rect rect, std::string text_display ) {
	ncplane_set_base( text_display_plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 0, 150, 0 ) );
	ncplane_putstr_yx( text_display_plane, calculate_centered( rect.size.rows, 1 ), calculate_centered( rect.size.cols, static_cast<int>( text_display.length() ) ), text_display.c_str() );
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
void draw_drying_screen( DryingScreen &drying_screen ) {

	//draw rack slots
	draw_drying_rack( drying_screen );

	if ( drying_screen.fill_slot_popup_open ) {

		draw_popup( drying_screen );

		if ( drying_screen.fill_slot_popup.show_drop_down ) {

			draw_item_drop_down_menu( drying_screen.fill_slot_popup.drop_down_menu );

		}

		if ( drying_screen.slot_contents_popup_open ) {

			draw_slot_contents( drying_screen.slot_contents_popup );

		}

		//draw spinner 

		if ( drying_screen.fill_slot_popup.show_amount_spinner ) {

			draw_spinner( drying_screen );

		}

	} else {
		clear_popup( drying_screen );
	}

}
