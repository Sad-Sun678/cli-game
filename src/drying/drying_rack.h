#pragma once
#include <ui/ui_types.h>
#include <sim/plants.h>
#include <sim/player.h>
#include <drying/drying_layout.h>
#include <notcurses/notcurses.h>
#include <string>
#include <vector>

// ---- Types ----

enum DryingRackComponentType : size_t {
	background_panel = 0,
	cover_panel = 1,
	total_component_slot_count = 2,
};

struct RackSlotClickableComponent{
	UiInteractable button;
	DryingRackComponentType type;
};
//TODO: tracking parent and slot indexes & having the dryingslotselection struct is code smell and should be looked into as these can and will drift 
struct RackSlot{
	std::vector<Rect> component_rects = {};
	std::vector<ncplane*> component_plane_ptrs = {};
	std::vector<RackSlotClickableComponent> clickable_components = {};
	float max_weight = 125.0f; 
	std::vector<Flower> contents = {};
	size_t parent_rack_index = 0;
	size_t slot_index = 0;
	bool is_drying = false;
};

struct DryingSlotSelection{
	size_t parent_rack_index = 0;
	size_t slot_index = 0;
	int tier = 0;
};

struct DryingRack{
	std::vector<RackSlot> slots = {};
	size_t slot_count = 5;
	float drying_rate = 0.985f;
};



// ---- Setup ----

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

// ---- Weight ----

float calculate_slot_current_weight( RackSlot &slot ) {

	float slot_weight = 0;

	for ( Flower &flower : slot.contents ) {
		slot_weight += static_cast<float>( flower.quantity ) * flower.size;
	}

	return slot_weight;
}

// void withdraw_selection_to_player_inventory( Player &player, DryingScreen &drying_screen ) {
// }

void put_flowers_in_drying_slot( RackSlot &drying_slot, Flower flower, int quantity ) {
	flower.quantity = quantity;
	drying_slot.contents.push_back( flower );

}
