#include <notcurses/notcurses.h>
// #include <sim/plants.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <variant>
#include <set>
#include <unordered_set>
#include <sim/player.h>
#include <drying/drying_screen.h>
#include <ui/ui_types.h>
#include <garden/garden.h>
#include <ui/dialog.h>
#include <ui/ui_manager.h>
#include <game_manager.h>
#include <ui/click_input.h>
#include <ui/button_bindings.h>
#include <shop/shop_screen.h>
#include <ui/stat_panel.h>
#include <debug.h>



using namespace std::chrono;

void run_game_tick( std::chrono::_V2::steady_clock::time_point &now, std::chrono::_V2::steady_clock::time_point &last_event_time, GameManager &game_manager ) {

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
				//update plantable seeds
				draw_garden_panel( ui_manager.garden_screen.garden );
				draw_seed_option_buttons( ui_manager.garden_screen );
				draw_player_stat_panel( ui_manager.player_stat_panel.player_plane, player );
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
				draw_player_stat_panel( ui_manager.player_stat_panel.player_plane, player );
				draw_shop_screen( ui_manager );
				draw_inventory_display( inventory_display );
				handle_player_purchase( ui_manager.shop_screen.shop_cluster.buy_options.for_sale_buttons.listings, player, ui_manager.garden_screen.seeds_menu.needs_refresh );

				break;

			}

			case( GameScreens::drying ) : {

				DryingScreen &drying_screen = ui_manager.drying_screen;

				wipe_drying_screen( ui_manager );

				if( ui_manager.drying_screen.fill_slot_popup.drop_down_menu.needs_refresh ) {
					init_drop_down_menu( player, drying_screen, drying_screen.root );
					init_drop_down_menu_on_clicks( drying_screen, player );
				}

				if ( drying_screen.slot_contents_popup_open && drying_screen.slot_contents_popup.needs_rebuild ) {
					// operates under the assumption that flag is only ever set when an occupied slot is clicked
					SlotContentsPopup &contents_popup = drying_screen.slot_contents_popup;
					RackSlot &selected_slot = drying_screen.drying_racks.at( drying_screen.selected_rack ).slots.at( drying_screen.selected_slot.slot_index );  

					init_slot_contents( contents_popup, drying_screen.layout.contents, drying_screen.root);

					for( ContentSlot &slot : contents_popup.slots ) {

						ncplane_destroy( slot.display_plane );

						for ( ncplane* &tier_plane : slot.tier_button_planes ){
							ncplane_destroy( tier_plane );
						}

					}

					contents_popup.slots.clear();

					for ( size_t i = 0; i < contents_popup.display_planes.size(); i++ ) {

						ncplane *plane = contents_popup.display_planes.at( i );
						Rect &rect = contents_popup.display_rects.at( i );
						std::string name = contents_popup.item_names.at( i );
						std::vector<UiInteractable> tier_buttons; 
						std::vector<ncplane*> tier_planes;
						std::set<int> tiers = {};

						for ( size_t j = 0; j < selected_slot.contents.size(); j++ ) {

							Flower &bud = selected_slot.contents.at( j );

							if ( name == bud.name ) {
								tiers.insert( bud.tier );
							}

						}
						
						for( size_t k = 0; k < tiers.size(); k ++ ) {

							int gap = 1;
							Rect tier_rect = {
								.position = {
									.y = rect.position.y,
									.x = rect.position.x + rect.size.cols + ( drying_screen.layout.contents.tier_button_size.cols * static_cast<int>( k ) ) + gap
								},
								.size = drying_screen.layout.contents.tier_button_size
							};

							gap ++;

							UiInteractable tier_button = construct_ui_interactable( tier_rect, " ", true, [](){} );
							
							tier_buttons.push_back( tier_button );
							ncplane *tier_plane = build_ncplane( tier_rect, "tier_button", drying_screen.root );
							tier_planes.push_back( tier_plane );

						}
	
						contents_popup.slots.push_back( construct_content_slot( plane, rect, tier_buttons, tier_planes, name, i ) );

					}

				}

				draw_drying_screen( ui_manager.drying_screen );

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
	init_debug_harvests( game_manager.player );

	UiManager &ui_manager = game_manager.ui_manager;
	init_ui_manager( ui_manager, game_manager.player );

	if ( handle_ncurses_fail_open( ui_manager.terminal ) == 0 ) {

		struct timespec timepoint = {};

		ncplane_putstr_yx( ui_manager.main_screen, 0, 50,"cli-game. Click anywhere, press q to quit." );
		notcurses_render( ui_manager.terminal );

		assign_all_button_actions( game_manager );

		bool running = true;

		while ( running ) {

			auto now = Clock::now();
			static auto last_game_event_time = now;

			ncinput input{};
			//run game tick. 
			run_game_tick( now, last_game_event_time, game_manager );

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

				handle_dialog_draws( ui_manager.dialog_manager );

			}

		}

		notcurses_stop( ui_manager.terminal );

		return EXIT_SUCCESS;

	} else {
		return EXIT_FAILURE;
	}

}
