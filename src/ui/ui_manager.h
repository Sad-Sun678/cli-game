#pragma once

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <notcurses/notcurses.h>
#include <sim/player.h>
#include <garden/garden_screen.h>
#include <shop/shop_screen.h>
#include <drying/drying_screen.h>
#include <drying/drying_on_clicks.h>
#include <ui/dialog.h>
#include <ui/nav_cluster.h>
#include <ui/stat_panel.h>
#include <ui/terminal.h>
#include <ui/ui_types.h>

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

void init_garden_screen_for_ui_manager( UiManager &ui_manager, Player &player ) {
	GardenScreen &garden_screen = ui_manager.garden_screen;
	garden_screen.garden = init_garden( ui_manager.garden_screen.root );
	init_garden_interactables( ui_manager );
	garden_screen.seeds_menu = build_seed_selector_menu( player, ui_manager.garden_screen.garden, ui_manager.garden_screen.root );
	if ( garden_screen.plot_info_menu.open ){
		init_garden_plot_menu( garden_screen );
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