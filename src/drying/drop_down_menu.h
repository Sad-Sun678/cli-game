#pragma once
// The fill popup's strain list: one item per harvest, each with a row of tier buttons.
#include <ui/ui_types.h>
#include <sim/plants.h>
#include <drying/drying_layout.h>
#include <notcurses/notcurses.h>
#include <string>
#include <vector>

// ---- Types ----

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

// ---- Setup ----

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

// ---- Drawing ----

void draw_item_drop_down_menu( DropDownMenu &drop_down_menu ) {

	for ( DropDownItem &item : drop_down_menu.items ) {

		ncplane_set_base( item.plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255,0,200,0 ) );
		int text_len = static_cast<int>( item.text.length() );
		ncplane_putstr_yx( item.plane, calculate_centered( item.rect.size.rows, 1 ), calculate_centered( item.rect.size.cols, text_len ), item.text.c_str() );

		if( item.show_tier_buttons ) {

			for ( size_t i = 0; i < item.tier_buttons.size(); i++ ) {
				
				TierDisplayButton &tier_button = item.tier_buttons.at( i );

				ncplane_set_base( tier_button.plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255 ,242, 252, 56 ) );
				ncplane_putstr_yx( tier_button.plane, calculate_centered( tier_button.rect.size.rows, 1 ), calculate_centered( tier_button.rect.size.cols, static_cast<int>( tier_button.text.length() )  ), tier_button.text.c_str() );

			}

		}

	}

}
