#pragma once

#include "drying/drying_withdraw.h"
#include "ui/ui_types.h"
#include <cstddef>
#include <ui/ui_manager.h>
#include <vector>

// One clickable button and the plane it sits on.
// To make something new clickable: write an add_*_click_targets function and call it from
// gather_click_targets. Nothing else in this file needs to change.
struct ClickTarget {
	ncplane *plane;
	UiInteractable *button;
};

void add_nav_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	for ( auto &[nav_id, nav_option] : ui_manager.nav_cluster.nav_planes ) {
		targets.push_back( {nav_option.plane, &nav_option.button} );
	}

}

void add_dialog_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	auto screen_dialogs = ui_manager.dialog_manager.dialog_box.find( ui_manager.open_screen );
	if ( screen_dialogs == ui_manager.dialog_manager.dialog_box.end() ) {
		return;
	}

	for ( auto &[prompt, dialog] : screen_dialogs->second ) {

		if ( !dialog.open ) {
			continue;
		}

		for ( UiInteractable &button : dialog.buttons ) {
			targets.push_back( {dialog.panel, &button} );
		}

	}

}

void add_garden_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	Garden &garden = ui_manager.garden_screen.garden;
	for ( std::vector<Plot> &plot_row : garden.plots ) {

		for ( Plot &plot : plot_row ) {
			targets.push_back( {garden.panel, &plot.plot_button} );
		}

	}

}

void add_seed_option_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	for ( SeedOption &option : ui_manager.garden_screen.seeds_menu.plantable_seeds ) {
		targets.push_back( {option.panel, &option.button} );
	}

}

void add_shop_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	for ( auto &[sell_label, sell_option] : ui_manager.shop_screen.shop_cluster.sell_options.button_cluster ) {
		targets.push_back( {sell_option.panel, &sell_option.button} );
	}

	for ( InventoryOption &option : ui_manager.shop_screen.shop_cluster.inventory_display.options ) {
		targets.push_back( {option.panel, &option.button} );
	}

	for ( auto &increment_option: ui_manager.shop_screen.shop_cluster.sell_options.increment_cluster.amount_buttons ) {
		targets.push_back( {increment_option.panel, &increment_option.button} );
	}

	for ( size_t i = 0; i < ui_manager.shop_screen.shop_cluster.buy_options.for_sale_buttons.listings.size(); i++ ) {

		ShopListing &listing = ui_manager.shop_screen.shop_cluster.buy_options.for_sale_buttons.listings.at(i);

		for( size_t k = 0; k < listing.operator_buttons.size(); k++ ) {
			OperatorButton &operator_button = listing.operator_buttons.at(k);
			targets.push_back( { listing.component_plane_ptrs.at( operator_button.slot ), &operator_button.button } );
		}
	} 

}
void add_drying_rack_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	ClickTarget target;

	for(size_t i = 0; i < ui_manager.drying_screen.drying_racks.at(ui_manager.drying_screen.selected_rack).slots.size(); i++){

		for( auto& button : ui_manager.drying_screen.drying_racks.at( ui_manager.drying_screen.selected_rack ).slots.at( i ).clickable_components ) {

			target.button = &button.button;

			for( ncplane* &plane : ui_manager.drying_screen.drying_racks.at( ui_manager.drying_screen.selected_rack ).slots.at( i ).component_plane_ptrs ){
				target.plane = plane;
				targets.push_back( target );
			}

		}

	}

}
// holy shit i dont know why i started making this, im so baked right now..... anyways could use it later 
// i did in fact use it later but not exaclty in that same form kept the loop, dropped the button build... 
void add_withdraw_menu_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {
	ClickTarget target = {};
	DryingWithdrawMenu &withdraw_menu = ui_manager.drying_screen.withdraw_menu; 

	for (size_t i = 0; i < withdraw_menu.listings.size(); i++ ) {
		target.button = &withdraw_menu.listings.at(i).button;
		target.plane = withdraw_menu.display_planes.at( i );
		targets.push_back( target );
	}

}

void add_content_listing_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	ClickTarget target = {};

	for ( ContentSlot &content_slot : ui_manager.drying_screen.slot_contents_popup.slots ) {

		target.button = &content_slot.button;
		target.plane = content_slot.display_plane;

		targets.push_back( target );
	}

}

void add_contents_tier_button_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ){
	ClickTarget target;
	
	for ( ContentSlot &slot_content_listing : ui_manager.drying_screen.slot_contents_popup.slots ){

		for ( size_t i = 0; i < slot_content_listing.tier_button_planes.size(); i++ ) {

			target = {
				.plane = slot_content_listing.tier_button_planes.at( i ),
				.button = &slot_content_listing.tier_buttons.at( i )
			};

			targets.push_back( target );
		}
	}
}
void add_popup_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {
	ClickTarget target;

	for ( size_t i = 0; i < ui_manager.drying_screen.fill_slot_popup.interactable_components.size(); i++ ) {

		PopupInteractable &interactable = ui_manager.drying_screen.fill_slot_popup.interactable_components.at( i );

		target = {
			.plane = interactable.plane,
			.button = &interactable.button
		};

		targets.push_back( target );

	}

	// TODO: Split thte spinner button loop into its own add click target function
	if( ui_manager.drying_screen.fill_slot_popup.show_amount_spinner ) {

		for( SpinnerButton &spinner_button : ui_manager.drying_screen.fill_slot_popup.amount_spinner.spinner_buttons ) {

			target = {
				.plane = spinner_button.plane,
				.button = &spinner_button.button
			};

			targets.push_back( target );

		} 

	}


}

void add_drop_down_click_targets( UiManager &ui_manager, std::vector<ClickTarget> &targets ) {

	for ( size_t i = 0; i < ui_manager.drying_screen.fill_slot_popup.drop_down_menu.items.size(); i++ ) {

		DropDownItem &item = ui_manager.drying_screen.fill_slot_popup.drop_down_menu.items.at( i );
		

		ClickTarget target = {
			.plane = item.plane,
			.button = &item.button
		};

		targets.push_back( target );

	}

}
// Everything that can be clicked right now. Built fresh on every click so no pointer
// outlives the vector it points into.
std::vector<ClickTarget> gather_click_targets( UiManager &ui_manager ) {

	std::vector<ClickTarget> targets;

	add_nav_click_targets( ui_manager, targets );
	add_dialog_click_targets( ui_manager, targets );

	switch ( ui_manager.open_screen ) {

		case( GameScreens::garden ) : {

			add_garden_click_targets( ui_manager, targets );
			add_seed_option_click_targets( ui_manager, targets );
			break;

		}

		case( GameScreens::shop ) : {

			add_shop_click_targets( ui_manager, targets );

			break;

		}

		case ( GameScreens::drying ) : {

			add_drying_rack_click_targets( ui_manager, targets );

			if( ui_manager.drying_screen.fill_slot_popup_open  ) {

				add_popup_click_targets( ui_manager, targets ); 
				
				if ( ui_manager.drying_screen.fill_slot_popup.show_drop_down ){
					add_drop_down_click_targets( ui_manager, targets ); 
				}
				//TODO: do something about this loop right here.... 
				for( DropDownItem &item : ui_manager.drying_screen.fill_slot_popup.drop_down_menu.items ) {

					if ( item.show_tier_buttons ) {

						for ( TierDisplayButton &tier_button : item.tier_buttons ) {

							ClickTarget tier_target = {
								.plane = tier_button.plane,
								.button = &tier_button.button
							};

							targets.push_back( tier_target );

						}

					}

				}
				if( ui_manager.drying_screen.slot_contents_popup_open ) {
					add_contents_tier_button_click_targets( ui_manager, targets );
					add_content_listing_click_targets(ui_manager, targets);
				}

				if( ui_manager.drying_screen.withdraw_menu_open ) {
					add_withdraw_menu_click_targets( ui_manager, targets );
				}


			}

			break;
		}

		case( GameScreens::none ) : {
			break;
		}

	}

	return targets;

}

bool is_click_on_plane( ncplane *plane, CellPosition clicked_pos ) {
	return translate_abs( plane, clicked_pos );
}

bool is_target_plane( ncplane *plane, std::vector<ClickTarget> const &targets ) {

	for ( ClickTarget const &target : targets ) {

		if ( target.plane == plane ) {
			return true;
		}

	}

	return false;

}

// Walks the planes from the top of the pile down and returns the first one that is both
// under the click and holds a target. A plane on top blocks the ones below it, so clicking
// an open dialog's background doesn't reach the garden underneath.
ncplane* find_topmost_clicked_plane( UiManager &ui_manager, std::vector<ClickTarget> const &targets, CellPosition clicked_pos ) {

	for ( ncplane *plane = ncpile_top( ui_manager.main_screen ); plane != nullptr; plane = ncplane_below( plane ) ) {

		if ( is_target_plane( plane, targets ) && is_click_on_plane( plane, clicked_pos ) ) {
			return plane;
		}

	}

	return nullptr;

}

UiInteractable* find_clicked_button( ncplane *plane, std::vector<ClickTarget> const &targets, CellPosition clicked_pos ) {

	CellPosition position_in_plane = clicked_pos;
	translate_abs( plane, position_in_plane );

	for ( ClickTarget const &target : targets ) {

		if ( target.plane == plane && target.button->enabled && rect_contains( target.button->hitbox, position_in_plane ) ) {
			return target.button;
		}

	}

	return nullptr;

}

void handle_click( UiManager &ui_manager, CellPosition clicked_pos ) {

	std::vector<ClickTarget> targets = gather_click_targets( ui_manager );

	ncplane *clicked_plane = find_topmost_clicked_plane( ui_manager, targets, clicked_pos );
	if ( clicked_plane == nullptr ) {
		return;
	}

	UiInteractable *clicked_button = find_clicked_button( clicked_plane, targets, clicked_pos );
	if ( clicked_button != nullptr ) {
		clicked_button->on_click();
	}

}
