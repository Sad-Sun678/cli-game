#pragma once
// List of strain names in the selected slot, shown while the fill popup is open.
#include <ui/ui_types.h>
#include <drying/drying_layout.h>
#include <notcurses/notcurses.h>
#include <string>
#include <unordered_set>
#include <set>
#include <vector>

// ---- Types ----
struct ContentSlot{
	ncplane *display_plane = nullptr;
	Rect rect = {};
	std::vector<UiInteractable> tier_buttons = {};
	std::vector<ncplane*> tier_button_planes = {};
	std::string item_name = "default";
	size_t index;
	bool needs_rebuild = false;
};
struct SlotContentsPopup{
	std::vector<ncplane*> display_planes = {};
	std::vector<Rect> display_rects = {};
	std::vector<UiInteractable> display_buttons = {};
	std::vector<std::string> item_names = {};
	std::vector<ContentSlot> slots = {};
	bool needs_rebuild = true;

};

// ---- Setup ----

ContentSlot construct_content_slot( ncplane* plane, Rect &rect, std::vector<UiInteractable> &tier_buttons, std::vector<ncplane*> &tier_button_planes, std::string &item_name, size_t &index ) {
	ContentSlot slot = {
		.display_plane = plane,
		.rect = rect,
		.tier_buttons = tier_buttons,
		.tier_button_planes = tier_button_planes,
		.item_name = item_name,
		.index = index,
		.needs_rebuild = false
	};
	return slot;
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

std::vector<ncplane*> construct_planes_from_rects( std::vector<Rect> &rects, std::string plane_name, ncplane *screen ) {

	std::vector<ncplane*> planes = {};

	for ( Rect rect : rects ) {
		planes.push_back( build_ncplane( rect, plane_name, screen ) );
	}

	return planes;

};

std::vector<Rect> build_content_display_rects( size_t name_vec_size, Rect &content_anchor ) {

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

void init_slot_contents( SlotContentsPopup &slot_contents, DryingContentsLayout &layout, ncplane *screen ) {

	slot_contents.display_planes = {};
	slot_contents.display_rects = {};
	slot_contents.item_names = build_unique_names( slot_contents.item_names );

	slot_contents.display_rects = build_content_display_rects( slot_contents.item_names.size(), layout.content_display_anchor );
	slot_contents.display_planes = construct_planes_from_rects( slot_contents.display_rects, "content_display_listing", screen );
	slot_contents.needs_rebuild = false;

}

std::vector<UiInteractable> build_tier_button_interactable( std::set<int> &tiers, Rect &rect, DryingContentsLayout &contents_layout ) {

	std::vector<UiInteractable> tier_buttons = {};

	for( size_t k = 0; k < tiers.size(); k ++ ) {

		int gap = 1;

		Rect tier_rect = {
			.position = {
				.y = rect.position.y,
				.x = rect.position.x + rect.size.cols + ( contents_layout.tier_button_size.cols * static_cast<int>( k ) ) + gap
			},
			.size = contents_layout.tier_button_size
		};

		gap ++;

		UiInteractable tier_button = construct_ui_interactable( tier_rect, " ", true, [](){} );
		
		tier_buttons.push_back( tier_button );

	}

	return tier_buttons;
}
std::vector<ncplane*> build_tier_planes( std::vector<UiInteractable> &tier_buttons, ncplane* &drying_screen_root ) {

	std::vector<ncplane*> tier_planes;

	for( UiInteractable &button : tier_buttons ) {
		ncplane *tier_plane = build_ncplane( button.hitbox, "tier_button", drying_screen_root);
		tier_planes.push_back( tier_plane );
	}

	return tier_planes;
} 
std::set<int> build_flower_tiers_for_slot( std::vector<Flower> &contents, std::string name ) {

	std::set<int> tiers; 

	for ( size_t j = 0; j < contents.size(); j++ ) {

		Flower &bud = contents.at( j );

		if ( name == bud.name ) {
			tiers.insert( bud.tier );
		}

	}

	return tiers;
}


// ---- Drawing ----

void draw_slot_contents( SlotContentsPopup &slot_contents_popup ) {

	// std::vector<ncplane*> &planes = slot_contents_popup.display_planes;

	for ( size_t j = 0; j < slot_contents_popup.slots.size(); j++ ) {

		ContentSlot &slot = slot_contents_popup.slots.at( j );
		Rect &display_rect = slot.rect;
		std::string text = slot.item_name;
		ncplane *plane = slot.display_plane;
		ncplane_set_base( plane, " ", 0, NCCHANNELS_INITIALIZER( 255,255,255, 56, 57, 100 ) );
		ncplane_putstr_yx( plane, calculate_centered(display_rect.size.rows, 1), calculate_centered( display_rect.size.cols, static_cast<int>( text.length() ) ), text.c_str() );
		for ( ncplane* &tier_plane : slot.tier_button_planes ) {
			ncplane_set_base( tier_plane, " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 100, 50, 50 ) );
		}
	}

}
void clear_content_slots( std::vector<ContentSlot> &slots ) {

	for( ContentSlot &slot : slots ) {

		ncplane_destroy( slot.display_plane );

		for ( ncplane* &tier_plane : slot.tier_button_planes ){
			ncplane_destroy( tier_plane );
		}

	}

	slots.clear();

};
