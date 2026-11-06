#include <notcurses/notcurses.h>
// #include <plants.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <player.h>

#include <ui_types.h>
#include <garden.h>
#include <dialog.h>
#include <ui_manager.h>
#include <game_manager.h>
#include <click_input.h>
#include <button_bindings.h>
#include <shop_screen.h>
#include <stat_panel.h>
#include <debug.h>

using namespace std::chrono;

void run_game_tick( std::chrono::_V2::steady_clock::time_point &now, std::chrono::_V2::steady_clock::time_point &last_event_time, GameManager &game_manager, ncplane* stat_panel ) {

	//TODO 
	//REMOVE STAT PANEL FROM SIG AND HAVE UI MANAGER TRACK IT FROM THE GARDENSCREEN MANAGER
	UiManager &ui_manager = game_manager.ui_manager;
	Player &player = game_manager.player;
	InventoryDisplay &inventory_display = ui_manager.shop_screen.shop_cluster.inventory_display;

	if ( now - last_event_time >= milliseconds( 120 ) ) {

		last_event_time = now;
		//Draw
		wipe_plane( ui_manager.garden_screen.garden.panel );
		
		switch ( ui_manager.open_screen ) {

			case( GameScreens::garden ) : {

				if ( game_manager.ui_manager.garden_screen.seeds_menu.needs_refresh ) {
					refresh_seed_selector_menu( player, ui_manager.garden_screen.garden, ui_manager.garden_screen.root, ui_manager.garden_screen.seeds_menu );
				}

				draw_garden_panel( ui_manager.garden_screen.garden );
				draw_seed_option_buttons( ui_manager.garden_screen );
				draw_player_stat_panel( stat_panel,player );
				std::string active_garden_seed_idx = std::to_string( ui_manager.garden_screen.garden.active_seed_index );
				std::string debug_string = "Active Index: " + active_garden_seed_idx;
				std::string amount = std::to_string( player.pots.size() );
				std::string pot_count = "Pot Count: " + amount;
				push_debug_text( debug_string,{20,30},ui_manager.garden_screen.root );
				push_debug_text( pot_count, {21, 30}, ui_manager.garden_screen.root );

				break;

			}

			case( GameScreens::shop ) : {

				refresh_inventory_display( inventory_display, player, ui_manager.shop_screen.root );
				wipe_shop_screen( ui_manager );
				draw_player_stat_panel( stat_panel,player );
				draw_shop_screen( ui_manager );
				draw_inventory_display( inventory_display );

				break;

			}

			case( GameScreens::none ) : {
				break;
			}

		}

		draw_nav_cluster( ui_manager );
		//Tick Logic
		grow_garden_plants( ui_manager.garden_screen.garden );

	}

}

void handle_input_timeout( timespec &timepoint ) {

	long timeout = 120000000;
	long cap = 1000000000;

	clock_gettime( CLOCK_MONOTONIC, &timepoint );

	if ( timepoint.tv_nsec + timeout >= cap ) {

		timepoint.tv_nsec -= cap;
		timepoint.tv_sec += 1;

	}

	timepoint.tv_nsec += timeout;

}

int main() {

	GameManager game_manager;
	game_manager.player = create_player();

	init_debug_inventory( game_manager.player.seed_pouch, game_manager.player.pots );

	UiManager &ui_manager = game_manager.ui_manager;
	init_ui_manager( ui_manager, game_manager.player );
	// Done here, not in init_shop_screen, because the sell button needs the player and economy,
	// which UiManager can't see. All live in game_manager, so the lambdas' references stay valid.

	if ( handle_ncurses_fail_open( ui_manager.terminal ) == 0 ) {

		struct timespec timepoint = {};

		ncplane *stat_panel = init_player_stat_panel( ui_manager.main_screen );
		// ncplane *shop_button_panel = init_shop_button_panel(ui_manager.main_screen);

		ncplane_putstr_yx( ui_manager.main_screen, 0, 50,"cli-game. Click anywhere, press q to quit." );
		notcurses_render( ui_manager.terminal );

		assign_all_button_actions(game_manager);

		bool running = true;

		while ( running ) {

			auto now = Clock::now();
			static auto last_game_event_time = now;

			ncinput input{};
			//run game tick. 
			run_game_tick( now, last_game_event_time, game_manager, stat_panel );

			notcurses_render( ui_manager.terminal );

			handle_input_timeout( timepoint );

			uint32_t key = notcurses_get( ui_manager.terminal, &timepoint, &input );

			if ( input.evtype == NCTYPE_RELEASE ) {
				continue;
			}

			if ( key == 'q' ) {
				running = false;
			} else if ( key == NCKEY_BUTTON1 ) {

				// input.y / input.x are the clicked cell, counted from the top-left of the terminal.
				ui_manager.clicked_pos = {input.y, input.x};
				handle_click( ui_manager, ui_manager.clicked_pos );

				if ( translate_abs( stat_panel, ui_manager.clicked_pos ) == true ) {
					ncplane_putstr_yx( ui_manager.main_screen, 10, 0, "Clicked on player stat panel!" );
				}

				handle_dialog_draws( ui_manager.dialog_manager );

			}

		}

		notcurses_stop( ui_manager.terminal );

		return EXIT_SUCCESS;

	} else {
		return EXIT_FAILURE;
	}

}
