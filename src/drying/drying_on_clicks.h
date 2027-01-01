#pragma once
// What happens when something on the drying screen is clicked.
#include <drying/drying_screen.h>
#include <sim/player.h>
#include <string>
#include <vector>

void update_spinner_amount_text( DryingScreen &drying_screen ) {
	AmountSpinner &amount_spinner = drying_screen.fill_slot_popup.amount_spinner;
	amount_spinner.spinner_buttons.at( amount_spinner.ticker_display_index ).text_display = float_to_string( drying_screen.fill_slot_popup.amount_spinner.total_weight );
}

void do_tier_button_on_click( DryingScreen &drying_screen, std::string text, size_t harvest_index, size_t tier_index, Player &player ) {
	//TODO: refactor this into a list of seperate functions

	//Heres one 
	drying_screen.fill_slot_popup.amount_spinner.selected_text_display.text = text;
	drying_screen.fill_slot_popup.show_amount_spinner = true;
	drying_screen.fill_slot_popup.amount_spinner.amount = 0;
	drying_screen.fill_slot_popup.amount_spinner.total_weight = 0;

	update_spinner_amount_text( drying_screen ); 

	//Heres another  
	SelectedItem selected_item;
	selected_item.inventory_index = harvest_index;
	selected_item.tier_index = tier_index;
	selected_item.total_weight = static_cast<float>( player.inventory.wet_product.at( harvest_index ).flowers.at( tier_index ).quantity ) * player.inventory.wet_product.at( harvest_index ).flowers.at( tier_index ).size;
	selected_item.single_item_weight = static_cast<float>( player.inventory.wet_product.at( harvest_index ).flowers.at( tier_index ).size );
	drying_screen.fill_slot_popup.amount_spinner.selected_item = selected_item;

}

void ready_spinner_for_update( DryingScreen &drying_screen, AmountSpinner &amount_spinner ) {

	// set flag for rebuild of spinner 
	drying_screen.fill_slot_popup.drop_down_menu.needs_refresh = true;

	// clean up spinner 
	amount_spinner.total_weight = 0;
	amount_spinner.amount = 0;
	update_spinner_amount_text( drying_screen );
	drying_screen.fill_slot_popup.show_amount_spinner = false;

}

void submit_contents( DryingScreen &drying_screen, Player &player ) {

	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack).slots.at(drying_screen.selected_slot.slot_index);
	AmountSpinner &amount_spinner = drying_screen.fill_slot_popup.amount_spinner;

	if ( amount_spinner.amount != 0 ) {

		Flower &selected_flower = player.inventory.wet_product.at( amount_spinner.selected_item.inventory_index ).flowers.at( amount_spinner.selected_item.tier_index );
		std::vector<Flower> &player_inventory = player.inventory.wet_product.at( amount_spinner.selected_item.inventory_index ).flowers;

		put_flowers_in_drying_slot( selected_slot, selected_flower, amount_spinner.amount );

		drying_screen.slot_contents_popup.needs_rebuild = true;
		drying_screen.slot_contents_popup_open = true;

		// need to remove amount from player vec 
		transact_spinner_amount_from_inventory( amount_spinner, selected_flower, player_inventory );

		cull_empty_wet_slots( player );

		ready_spinner_for_update( drying_screen, amount_spinner );

	}

}

bool spinner_can_increment( DryingScreen &drying_screen ) {

	AmountSpinner &amount_spinner = drying_screen.fill_slot_popup.amount_spinner;
	SelectedItem &selected_item = amount_spinner.selected_item;
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );
	float allowed_weight = selected_slot.max_weight - calculate_slot_current_weight( selected_slot );

	return has_stock_left_to_add( amount_spinner.total_weight, selected_item.total_weight ) && spinner_weight_not_at_slot_max( amount_spinner.total_weight, allowed_weight ) && spinner_can_fit_one_more_item( amount_spinner.total_weight, allowed_weight, selected_item.single_item_weight );

}

bool spinner_can_decrement( DryingScreen &drying_screen ) {
	return spinner_amount_above_zero( drying_screen.fill_slot_popup.amount_spinner.amount );
}

void init_drop_down_menu_on_clicks( DryingScreen &drying_screen, Player &player ) {

	for ( size_t i = 0; i < drying_screen.fill_slot_popup.drop_down_menu.items.size(); i++ ) {

		DropDownItem &item = drying_screen.fill_slot_popup.drop_down_menu.items.at( i );
		item.button.on_click = [ &drying_screen, i ](){ drying_screen.fill_slot_popup.drop_down_menu.items.at( i ).show_tier_buttons = !drying_screen.fill_slot_popup.drop_down_menu.items.at( i ).show_tier_buttons; };

		for ( TierDisplayButton &tier_button : item.tier_buttons ) {
			std::string text = player.inventory.wet_product.at( i ).genetics.name + " " + tier_button.text;
			tier_button.button.on_click = [ &drying_screen, &tier_button, i ,text, &player ](){ do_tier_button_on_click( drying_screen, text, i, tier_button.index, player ); };
		}

	}

}

void do_withdraw_menu_on_click( DryingScreen &drying_screen , WithdrawListing &listing, RackSlot &selected_slot, Player &player ) {

	DryingWithdrawMenu &menu = drying_screen.withdraw_menu;
	menu.tier_selection = listing.item_tier;
	std::vector<size_t> matching_indexes = gather_matching_indexes_from_slots( selected_slot.contents, listing.item_name, listing.item_tier );
	std::vector<Flower> matching_slot_contents = resolve_matching_indexes_in_slots( selected_slot.contents, matching_indexes );

	for ( size_t i = matching_indexes.size(); i > 0; i-- ){
		selected_slot.contents.erase( selected_slot.contents.begin() + static_cast<int>( matching_indexes.at( i - 1 ) ) );
	}
	for ( Flower &flower : matching_slot_contents ){
		put_weed_in_inventory( flower, player.inventory.dried_product );
	}
	update_player_weed_amount_counter( player );

	menu.needs_rebuild = true;
	drying_screen.slot_contents_popup.needs_rebuild = true;

}

void init_withdraw_menu_on_clicks(DryingScreen &drying_screen, Player &player) {
	//TODO: change sig to just take a direct reference to the drying_screen.withdraw_menu instead of a whole screen
	DryingWithdrawMenu &menu = drying_screen.withdraw_menu;
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );

	size_t index = 0;
	for ( WithdrawListing &listing : menu.listings ) {

		UiInteractable button = {};
		button.enabled = true;
		button.hitbox = drying_screen.withdraw_menu.display_rects.at( index );
		button.hitbox.position = {0,0};
		button.label = "";
		button.on_click = [&listing, &drying_screen, &selected_slot, &player](){
			do_withdraw_menu_on_click( drying_screen, listing, selected_slot, player );
		};

		menu.listings.at(index).button = button;

		index ++;
	}
}

void reset_slot_popup_flags( DryingScreen &drying_screen ) {

	DryingPopup &drying_popup = drying_screen.fill_slot_popup;

	drying_screen.slot_contents_popup.needs_rebuild = false;
	drying_screen.slot_contents_popup_open = false;
	drying_popup.show_drop_down = false;
	drying_popup.show_amount_spinner = false;
	drying_popup.show_slot_selection_marker = false;
	// fill_slot_popup_open left out intentionally cause it'd become untogglable where this function is called

}

/* on click function to be performed when a drying slot is clicked */
void drying_slot_clicked( DryingScreen &drying_screen, size_t rack_index, size_t slot_index ) {

	DryingSlotSelection previous_selection = drying_screen.selected_slot;
	DryingPopup &drying_popup = drying_screen.fill_slot_popup;

	drying_screen.selected_slot = build_slot_selection( drying_screen, drying_screen.drying_racks.at( rack_index ).slots.at( slot_index ) );

	reset_slot_popup_flags( drying_screen );

	drying_screen.slot_contents_popup.needs_rebuild = true;
	drying_screen.slot_contents_popup_open = true;

	if ( previous_selection.slot_index == drying_screen.selected_slot.slot_index && previous_selection.parent_rack_index == drying_screen.selected_slot.parent_rack_index ) {
		drying_screen.fill_slot_popup_open = !drying_screen.fill_slot_popup_open;
	} else {
		drying_screen.fill_slot_popup_open = true;
	}
	// TODO: Take a look at the fill_slot_popup_open flag and evaluate if I can remove it and just go based off
	// show_slot_selection_marker flag entirely since both states should be in step with eachother as far as I can see 
	drying_popup.show_slot_selection_marker = drying_screen.fill_slot_popup_open; 

};

void init_drying_slot_on_clicks( DryingScreen &drying_screen ) {

	for ( size_t i = 0; i < drying_screen.drying_racks.size(); i++ ) {

		for ( size_t j = 0; j < drying_screen.drying_racks.at( i ).slots.size(); j++ ) {

			RackSlot &slot = drying_screen.drying_racks.at( i ).slots.at( j );

			for (size_t k = 0; k < slot.clickable_components.size(); k++ ) {

				slot.clickable_components.at( k ).button.on_click = [ &drying_screen, i, j ](){ drying_slot_clicked( drying_screen, i, j ); };

			}

		}

	}

}
