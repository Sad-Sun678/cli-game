#pragma once

#include "drying/amount_spinner.h"
#include "drying/drying_rack.h"
#include "garden/garden.h"
#include "garden/plot_info_display.h"
#include "sim/plants.h"
#include <sim/inventory.h>
#include <drying/drying_withdraw.h>
#include <cstddef>
#include <garden/garden_screen.h>
#include <string>
#include <ui/nav_cluster.h>
#include <ui/terminal.h>
#include <ui/dialog.h>
#include <sim/player.h>
#include <drying/drying_screen.h>
#include <ui/ui_types.h>
#include <shop/shop_screen.h>
#include <drying/drying_screen.h>
#include <ui/stat_panel.h>
#include <notcurses/notcurses.h>
#include <vector>

struct UiManager{
	GardenScreen garden_screen;
	ShopScreen shop_screen;
	DryingScreen drying_screen;
	DialogManager dialog_manager;
	GameScreens open_screen;
	NavCluster nav_cluster;
	StatPanel player_stat_panel;
	ncplane *main_screen;
	notcurses *terminal;
	CellPosition clicked_pos;
	bool screens_ready;
};

void init_player_stat_panel( UiManager &ui_manager ) {

	ncplane *screen = ui_manager.main_screen;

	Rect player_stat_rect = { .position = { 0, 0 }, .size = { 3, 20 } };

	ncplane *player_plane = build_ncplane( player_stat_rect, "player_stats", screen );

	ui_manager.player_stat_panel.player_plane = player_plane;

}

void set_plot_at_selected_true( UiManager &ui_manager, CellPosition &cell_position ) {
	get_plot_at( ui_manager.garden_screen.garden, cell_position ).selected = true;
}

void handle_harvest_prompt_display( UiManager &ui_manager, Plot &selected_plot ) {

	DialogManager &dialog_manager = ui_manager.dialog_manager;
	GardenScreen &garden_screen = ui_manager.garden_screen; 

	if ( selected_plot.pot.has_value() ) {

		if ( selected_plot.pot.value().occupied ) {

			if ( selected_plot.pot.value().plant.has_value() ) {

				if ( selected_plot.pot.value().plant.value().lifecycle == Lifecycle::harvest ) {
					dialog_manager.dialog_box.at( GameScreens::garden ).at( Prompt::harvest_prompt ).open = true;
				} else {
					deselect_plot( garden_screen.garden, garden_screen.pending_plot );
				}

			}

		}

	}

}

void prompt_harvest_if_ready( UiManager &ui_manager, Plot &selected_plot ) {

	DialogManager &dialog_manager = ui_manager.dialog_manager; 
	if ( selected_plot.occupied && !dialog_manager.dialog_box.at( GameScreens::garden ).at( Prompt::harvest_prompt ).open ) {
		handle_harvest_prompt_display( ui_manager, selected_plot );
	}

}

void display_planting_prompt_if_dialog_not_open( DialogManager &dialog_manager ) {

	if ( !dialog_manager.dialog_box.at( GameScreens::garden ).at( Prompt::planting_prompt ).open ) {
		dialog_manager.dialog_box.at( GameScreens::garden ).at( Prompt::planting_prompt ).open = true;
	}

}

void handle_plot_button_click( UiManager &ui_manager, CellPosition clicked_plot ) {

	Garden &garden = ui_manager.garden_screen.garden;
	DialogManager &dialog_manager = ui_manager.dialog_manager;
	CellPosition &pending_plot = ui_manager.garden_screen.pending_plot;

	if ( !check_if_any_plots_selected( garden ) ) {

		pending_plot = clicked_plot;

		set_plot_at_selected_true( ui_manager, pending_plot );

		Plot &selected_plot = get_plot_at( garden, pending_plot );

		if ( selected_plot.occupied ) {

			ui_manager.garden_screen.plot_info_menu.open = true;
			ui_manager.garden_screen.plot_info_menu.needs_rebuild = true;

			if ( is_plot_harvestable( ui_manager.garden_screen.garden.plots[static_cast<size_t>( pending_plot.y )][static_cast<size_t>( pending_plot.x )] ) ) {
				prompt_harvest_if_ready( ui_manager, selected_plot );
			} else if ( is_plot_harvested( garden.plots[static_cast<size_t>( pending_plot.y )][static_cast<size_t>( pending_plot.x )] ) ) {
				display_planting_prompt_if_dialog_not_open( dialog_manager );
			}
			else {
				deselect_plot( garden, pending_plot );
			}

		} else {
			display_planting_prompt_if_dialog_not_open( dialog_manager );
			ui_manager.garden_screen.plot_info_menu.open = false;
		}

	}

}

std::vector<UiInteractable> build_plot_interactables( UiManager &ui_manager ) {

	std::vector<UiInteractable> plot_button_vector;
	UiInteractable plot_button;

	plot_button.enabled = true;

	Garden &garden = ui_manager.garden_screen.garden;

	for ( size_t i = 0; i < garden.plots.size(); i++ ) {

		for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

			CellPosition plot_position = {static_cast<int>( i ),static_cast<int>( j )};
			plot_button.hitbox = {plot_position, {1, 1}};
			// plot_position is copied into the lambda, so each plot's button remembers its own cell
			plot_button.on_click = [&ui_manager, plot_position](){handle_plot_button_click( ui_manager, plot_position );};
			plot_button_vector.push_back( plot_button );

		}

	}

	return plot_button_vector;

}

void init_garden_interactables( UiManager &ui_manager ) {

	Garden &garden = ui_manager.garden_screen.garden;

	std::vector<UiInteractable> interactables = build_plot_interactables( ui_manager );

	int vec_idx = 0;

	for ( size_t i = 0; i < garden.plots.size(); i++ ) {

		for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

			garden.plots[i][j].plot_button = interactables[static_cast<size_t>( vec_idx )];
			vec_idx ++;

		} 

	}

}

Garden init_garden( ncplane *screen ) {

	Garden garden;
	Size &garden_size = garden.layout.garden_rect.size;
	fill_garden_with_plots( garden_size.rows, garden_size.cols,garden );
	init_garden_panel( screen,garden );

	return garden;

}

void handle_harvest_dialog_choice_yes( GardenScreen &garden_screen, DryingScreen &drying_screen, Player &player, DialogBox &dialog ) {

	Garden &garden = garden_screen.garden;
	Harvest harvest = harvest_plot( garden.plots[static_cast<size_t>( garden_screen.pending_plot.y )][static_cast<size_t>( garden_screen.pending_plot.x )] );
	put_harvest_in_player_inventory( harvest, player );
	// the drying screen's drop-down lists wet harvests, so it has to pick up the new one
	drying_screen.fill_slot_popup.drop_down_menu.needs_refresh = true;
	garden.plots[static_cast<size_t>( garden_screen.pending_plot.y )][static_cast<size_t>( garden_screen.pending_plot.x ) ].pot.value().occupied = false;
	deselect_plot( garden, garden_screen.pending_plot );
	hide_dialog_panel( dialog );

}

void handle_harvest_dialog_choice_no( GardenScreen &garden_screen, DialogBox &dialog ) {

	Garden &garden = garden_screen.garden;
	deselect_plot( garden, garden_screen.pending_plot );
	hide_dialog_panel( dialog );

}

bool player_has_seeds( Player &player ) {
	return player.seed_pouch.size() > 0;
}

bool plot_has_pot( Plot &plot ) {
	return plot.pot.has_value();
}

bool player_has_pot( Player &player ) {
	return player.pots.size() > 0;
}

void sow_selected_seed_into_pot( Pot& pot, Player &player, size_t active_seed_index ) {

	std::vector<Seed> &pouch = player.seed_pouch;
	Seed selected_seed = pouch.at( active_seed_index ); //copy seed to avoid potential dangling reference in player.seed_pouch if erase ever is called out of order

	sow_seed( selected_seed, pot );
	pot.occupied = true;
	pouch.erase( pouch.begin() + static_cast<int>(active_seed_index) );

}

void place_selected_pot_on_plot( Plot &plot, Player &player, size_t selected_pot_index ) {

	Pot &selected_pot = player.pots.at( selected_pot_index );

	plot.pot = selected_pot;
	plot.occupied = true;
	//remove pot from inventory
	player.pots.erase( player.pots.begin() + static_cast<int>( selected_pot_index  ));

}

void cleanup_planting_dialog_panel( Garden &garden, const CellPosition &pending_pos, DialogBox &dialog ) {

	deselect_plot( garden, pending_pos );
	hide_dialog_panel( dialog );

}

void handle_planting_dialog_choice_yes( GardenScreen &garden_screen, DialogBox &dialog, Player &player ) {

	const CellPosition &pending_pos = garden_screen.pending_plot;
	Garden &garden = garden_screen.garden;
	Plot &selected_plot = garden.plots[static_cast<size_t>( pending_pos.y )][static_cast<size_t>( pending_pos.x )];
	size_t &active_seed_index = garden.active_seed_index;
	size_t &active_pot_index = player.selected_pot;

	try {

		if ( plot_has_pot( selected_plot ) ) {

			Pot &pot_on_plot = selected_plot.pot.value();

			if ( player_has_seeds( player ) ) {

				sow_selected_seed_into_pot( pot_on_plot, player, active_seed_index );
				// A seed has been removed so flag for refresh is set & is checked every game tick
				garden_screen.seeds_menu.needs_refresh = true;

			}

		} else if ( player_has_pot( player ) ) {
			place_selected_pot_on_plot( selected_plot, player, active_pot_index );
		}

		cleanup_planting_dialog_panel( garden, pending_pos, dialog );

	} catch ( const std::out_of_range& error ) {
		std::cerr<< "Error caught: " << error.what() << std::endl;
	}

}

void handle_planting_dialog_choice_no( Garden &garden, CellPosition &pending_plot, DialogBox &dialog ) {
	cleanup_planting_dialog_panel( garden, pending_plot, dialog);
}
std::vector<std::string> build_info_display_text( const Plot &selected_plot ) {
	std::vector<std::string> display_text = {};

	if ( selected_plot.pot.has_value() ) {

		const Pot &pot = selected_plot.pot.value();

		display_text = get_display_fields_from_pot( pot ); 

		if ( pot.plant.has_value() ) {

			const Plant &plant = pot.plant.value();
			std::vector<std::string> plant_text = get_display_fields_from_plant( plant );
			display_text.insert( display_text.end(), plant_text.begin(), plant_text.end() );


		}

	}

	return display_text;
}
Rect build_info_row_rect( int y_offset, int rows, CellPosition menu_anchor_pos ) {

	Rect display_rect = {
		.position = menu_anchor_pos,
		.size = {
			.rows = 1,
			.cols = 40
		}
	};

	display_rect.position.y += ( y_offset * rows );

	return display_rect;

}
void add_info_row( GardenPlotInfoMenu &plot_info_menu, ncplane *garden_screen_root, std::string label_text, int row, CellPosition &layout_anchor_pos ) {
	Rect display_rect = build_info_row_rect( 1, row, layout_anchor_pos );
	
	UiInteractable button = {
		.hitbox = {
			.position = {0,0},
			.size = display_rect.size
		},
		.label = label_text,
		.enabled = true,
		.on_click = [](){}
	};

	plot_info_menu.buttons.push_back( button );
	plot_info_menu.planes.push_back( build_ncplane( display_rect, "plot_display_item", garden_screen_root ) );

}
void init_garden_plot_menu( UiManager &ui_manager ){

	GardenScreen &garden_screen = ui_manager.garden_screen;
	GardenPlotInfoMenu &plot_info_menu = garden_screen.plot_info_menu; 
	const Plot &selected_plot = get_plot_at(garden_screen.garden, garden_screen.pending_plot);

	tear_down_plot_info_menu( plot_info_menu );

	std::vector<std::string> display_text = build_info_display_text( selected_plot );

	if ( garden_screen.plot_info_menu.open && !display_text.empty() ) { 

		for ( size_t i = 0; i < display_text.size(); i++ ) {

			add_info_row( plot_info_menu, garden_screen.root, display_text.at( i ), static_cast<int>( i ), plot_info_menu.layout.menu_anchor_pos );

		}

	}

}

void init_garden_screen_for_ui_manager( UiManager &ui_manager, Player &player ) {
	GardenScreen &garden_screen = ui_manager.garden_screen;
	garden_screen.garden = init_garden( ui_manager.garden_screen.root );
	init_garden_interactables( ui_manager );
	garden_screen.seeds_menu = build_seed_selector_menu( player, ui_manager.garden_screen.garden, ui_manager.garden_screen.root );
	if ( garden_screen.plot_info_menu.open ){
		init_garden_plot_menu( ui_manager );
	}

}

void init_dialog_boxes_for_ui_manager( UiManager &ui_manager ) {

		std::vector<std::string> dialog_filenames = {"src/dialog_text.txt"};
		ui_manager.dialog_manager = init_dialog_manager( dialog_filenames );
		register_dialog_boxes( ui_manager.main_screen,ui_manager.dialog_manager );

}

void open_shop_screen( UiManager *ui_manager ) {

	hide_screen_root( ui_manager -> drying_screen.root );
	hide_screen_root( ui_manager -> garden_screen.root );
	show_screen_root( ui_manager -> shop_screen.root );
	ui_manager -> open_screen = GameScreens::shop;

}

void open_garden_screen( UiManager *ui_manager ) {

	hide_screen_root( ui_manager -> shop_screen.root );
	hide_screen_root( ui_manager -> drying_screen.root);
	show_screen_root( ui_manager -> garden_screen.root );
	ui_manager -> open_screen = GameScreens::garden;

}
void open_drying_screen( UiManager *ui_manager ) {

	hide_screen_root( ui_manager -> garden_screen.root );
	hide_screen_root( ui_manager -> shop_screen.root );
	show_screen_root( ui_manager -> drying_screen.root );
	ui_manager -> open_screen = GameScreens::drying;
}

std::function<void()> determine_nav_option_lambda( NavOption &nav_option, UiManager &ui_manager ) {

	switch ( nav_option.nav_id ) {

		case( NavId::shop ):{
			return [&ui_manager](){open_shop_screen( &ui_manager );};
		}

		case( NavId::garden ):{
			return [&ui_manager](){open_garden_screen( &ui_manager );};
		}

		case( NavId::drying ):{
			return [&ui_manager](){open_drying_screen( &ui_manager );};
		}

		case( NavId::none ):{
			return [](){};
		}

	}

	return [](){};

};

void init_nav_cluster_for_ui_manager( UiManager &ui_manager ) {

	std::vector<NavOption> options;
	// every button is as wide as the longest label, so this has to be set before any are built
	ui_manager.nav_cluster.layout.button_size.cols = decide_nav_button_width();

	for ( int i = 0; i < static_cast<int>( NavId::none ); i++ ) {

		Rect option_rect = position_nav_cluster_option( i, ui_manager.nav_cluster.layout );


		u_int64_t background_color = pick_random_background_color();
		std::string button_label = return_string_from_enum_index( i ); 
		ncplane *plane = init_nav_option_plane( ui_manager.main_screen,option_rect, button_label );
		NavId nav_id = static_cast<NavId>( i );

		options.push_back( build_nav_option( plane, option_rect, background_color, button_label, nav_id ) );
		size_t index = static_cast<size_t>(i);
		NavId key = options[index].nav_id;
		NavOption &option = options[index];
		options[index].button.on_click = determine_nav_option_lambda( option, ui_manager );
		ui_manager.nav_cluster.nav_planes[key] = option;

	}

}

void init_shop_screen_for_ui_manager( UiManager &ui_manager ) {
	init_shop_screen( ui_manager.shop_screen, ui_manager.shop_screen.root );
}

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
void put_flowers_in_drying_slot( RackSlot &drying_slot, Flower flower, int quantity ) {
	flower.quantity = quantity;
	drying_slot.contents.push_back( flower );

}
void cull_empty_wet_slots( Player &player ) {

	std::vector<size_t> empty_harvest_indexes = {};

	for ( size_t i = 0; i < player.inventory.wet_product.size(); i++ ) {
		if ( player.inventory.wet_product.at( i ).flowers.empty() ){
			empty_harvest_indexes.push_back( i );
		}
	}
	// remove empty harvest vectors
	for( size_t j = empty_harvest_indexes.size(); j > 0; j-- ) {
		player.inventory.wet_product.erase( player.inventory.wet_product.begin() + static_cast<int>( empty_harvest_indexes[j - 1] ) );
	}

}
void transact_spinner_amount_from_inventory( AmountSpinner &amount_spinner, Flower &selected_flower, std::vector<Flower> &player_inventory ) {
	if ( selected_flower.quantity - amount_spinner.amount > 0 ) {
		selected_flower.quantity -= amount_spinner.amount; 
	} else {
		player_inventory.erase( player_inventory.begin() + static_cast<int>( amount_spinner.selected_item.tier_index ) );
	}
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
bool spinner_can_increment( DryingScreen &drying_screen ) {

	AmountSpinner &amount_spinner = drying_screen.fill_slot_popup.amount_spinner;
	SelectedItem &selected_item = amount_spinner.selected_item;
	RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );
	float allowed_weight = selected_slot.max_weight - calculate_slot_current_weight( selected_slot );

	return has_stock_left_to_add( amount_spinner.total_weight, selected_item.total_weight ) && spinner_weight_not_at_slot_max( amount_spinner.total_weight, allowed_weight ) && spinner_can_fit_one_more_item( amount_spinner.total_weight, allowed_weight, selected_item.single_item_weight );

}
bool spinner_amount_above_zero( int amount_spinner_amount ) {
	return amount_spinner_amount > 0;
}
bool spinner_can_decrement( DryingScreen &drying_screen ) {
	return spinner_amount_above_zero( drying_screen.fill_slot_popup.amount_spinner.amount );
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
void init_drying_screen_for_ui_manager( UiManager &ui_manager, Player &player ) {

	init_drying_screen( ui_manager.drying_screen, ui_manager.drying_screen.root, player );
	//init on clicks
	DryingScreen &drying_screen = ui_manager.drying_screen;

	init_drying_slot_on_clicks( drying_screen );

	for ( PopupInteractable &popup_interactable : drying_screen.fill_slot_popup.interactable_components ) {
		popup_interactable.button.on_click = [&drying_screen](){ drying_screen.fill_slot_popup.show_drop_down = !drying_screen.fill_slot_popup.show_drop_down; };
	}

	init_drop_down_menu_on_clicks( drying_screen, player );

	for ( SpinnerButton &spinner_button : drying_screen.fill_slot_popup.amount_spinner.spinner_buttons ) {
		
		if ( spinner_button.button_type == ButtonType::ticker ) {

			if ( spinner_button.text_display == drying_screen.layout.popup.spinner_layout.text.increment ) {
				spinner_button.button.on_click = [ &drying_screen ](){ if ( spinner_can_increment( drying_screen ) ) { increment_spinner( drying_screen.fill_slot_popup.amount_spinner ); update_spinner_amount_text( drying_screen ); } };
			} else {
				spinner_button.button.on_click = [ &drying_screen ](){ if ( spinner_can_decrement( drying_screen ) ) { decrement_spinner( drying_screen.fill_slot_popup.amount_spinner ); update_spinner_amount_text( drying_screen ); } };
			}
			
		}

		if ( spinner_button.button_type == ButtonType::submit ) {
			spinner_button.button.on_click = [&drying_screen, &player](){ submit_contents( drying_screen, player ); };
		}

	}

}

void init_ui_manager( UiManager &ui_manager, Player &player ) {

	ui_manager.terminal = init_ncurses();

	if ( handle_ncurses_fail_open( ui_manager.terminal ) == 0 ) {

		notcurses_mice_enable( ui_manager.terminal, NCMICE_BUTTON_EVENT );
		ui_manager.main_screen = notcurses_stdplane( ui_manager.terminal );
		ui_manager.garden_screen.root = create_screen_root( ui_manager.main_screen, "garden root" );
		ui_manager.shop_screen.root = create_screen_root( ui_manager.main_screen, "shop root" );
		ui_manager.drying_screen.root = create_screen_root( ui_manager.main_screen, "drying root" );
		//default for ui man is garden screen open
		ui_manager.open_screen = GameScreens::garden;
		hide_screen_root( ui_manager.shop_screen.root );
		hide_screen_root( ui_manager.drying_screen.root );

		init_garden_screen_for_ui_manager( ui_manager, player );

		init_shop_screen_for_ui_manager( ui_manager );

		init_drying_screen_for_ui_manager( ui_manager, player );

		init_dialog_boxes_for_ui_manager( ui_manager );

		init_player_stat_panel( ui_manager );

		init_nav_cluster_for_ui_manager( ui_manager );

	} else {
		throw std::runtime_error( "not curses failed to open! you're cooked! :(" );
	}

}

void draw_nav_cluster( UiManager &ui_manager ) {

	for ( auto i = ui_manager.nav_cluster.nav_planes.begin(); i != ui_manager.nav_cluster.nav_planes.end(); i ++ ) {

		NavOption &nav_option = i -> second;
		int label_x = calculate_centered( nav_option.rect.size.cols, static_cast<int>( nav_option.label.length() ) );
		ncplane_putstr_yx( nav_option.plane, 0, label_x, nav_option.label.c_str() );
		ncplane_set_base( nav_option.plane, " ", 0, nav_option.background_color );

	}

}

void draw_shop_screen( UiManager &ui_manager ) {

	//top level draw function. all shop draws are to be called from within here. 29-OCT-26
	ShopCluster &cluster = ui_manager.shop_screen.shop_cluster;
	draw_action_buttons( cluster );
	draw_sell_amount_increment_buttons( cluster );
	draw_sell_counter( cluster );
	draw_buy_cluster( ui_manager.shop_screen.shop_cluster.buy_options );

}

void wipe_shop_screen( UiManager &ui_manager ) {

	SellCluster &cluster = ui_manager.shop_screen.shop_cluster.sell_options;
	SellCounter &counter = ui_manager.shop_screen.shop_cluster.sell_options.counter;

	for ( auto iter = cluster.button_cluster.begin(); iter != cluster.button_cluster.end(); iter++ ) {
		wipe_plane( iter ->second.panel );
	}

	for ( auto &it : cluster.increment_cluster.amount_buttons ) {
		wipe_plane( it.panel );
	}

	wipe_plane( counter.panel );

}

void wipe_drying_screen( UiManager &ui_manager ) {
	
	DryingScreen &drying_screen = ui_manager.drying_screen;

	for ( ncplane* &plane : drying_screen.initialized_planes ) {

		wipe_plane( plane );

	}

	for ( ncplane* &menu_plane : drying_screen.fill_slot_popup.drop_down_menu.planes ) {
		wipe_plane( menu_plane );
	}

	for ( ncplane* &listing_plane : drying_screen.withdraw_menu.display_planes ) {
		wipe_plane(listing_plane);
	}



}