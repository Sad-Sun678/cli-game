#pragma once
// The -/+ spinner that picks how much of the selected tier goes into a slot, with its
// amount displays, selected item label, and submit button.
#include <ui/ui_types.h>
#include <drying/drying_layout.h>
#include <drying/drying_rack.h>
#include <notcurses/notcurses.h>
#include <cassert>
#include <string>
#include <vector>

// ---- Types ----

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

// ---- Setup ----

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

// ---- Drawing ----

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

// ---- Amount changes ----

bool has_stock_left_to_add( float spinner_current_weight, float amount_in_inventory ) {
	// does the player have more buds than the spinner has queued ?
	return ( spinner_current_weight < amount_in_inventory );

}

bool spinner_weight_not_at_slot_max(float spinner_current_weight, float slot_remaining_weight ) {
	// is the spinners weight under the number passed in ?
	return spinner_current_weight < slot_remaining_weight;

}

bool spinner_can_fit_one_more_item( float spinner_current_weight, float slot_remaining_weight, float item_size ) {
	// if one more bud were added would the spinners weight be at or under the number passed in
	return spinner_current_weight + item_size <= slot_remaining_weight;

}

bool spinner_amount_above_zero( int amount_spinner_amount ) {
	return amount_spinner_amount > 0;
}

float calculate_weight( int current_amount, float single_item_weight ) {
	return static_cast<float>( current_amount ) * single_item_weight;
}

void increment_spinner( AmountSpinner &amount_spinner ) {
	amount_spinner.amount += 1;
	amount_spinner.total_weight = calculate_weight( amount_spinner.amount, amount_spinner.selected_item.single_item_weight );
}

void decrement_spinner( AmountSpinner &amount_spinner ) {
	amount_spinner.amount -= 1;
	amount_spinner.total_weight = calculate_weight( amount_spinner.amount, amount_spinner.selected_item.single_item_weight );
}

void transact_spinner_amount_from_inventory( AmountSpinner &amount_spinner, Flower &selected_flower, std::vector<Flower> &player_inventory ) {
	if ( selected_flower.quantity - amount_spinner.amount > 0 ) {
		selected_flower.quantity -= amount_spinner.amount; 
	} else {
		player_inventory.erase( player_inventory.begin() + static_cast<int>( amount_spinner.selected_item.tier_index ) );
	}
}
