#pragma once

#include "garden/plot_info_display.h"
#include <garden/garden.h>
#include <garden/seed_selector.h>

struct GardenScreen{
	ncplane *root; // full-terminal parent of every garden plane; moved off-screen to hide the screen
	Garden garden;
	GameScreens key = GameScreens::garden;
	SeedPouchSelectorMenu seeds_menu;
	GardenPlotInfoMenu plot_info_menu = {};
	CellPosition pending_plot;
};

void draw_seed_option_buttons( GardenScreen &garden_screen ) {

	for ( size_t i = 0; i < garden_screen.seeds_menu.plantable_seeds.size(); i++ ) {

		SeedOption &option = garden_screen.seeds_menu.plantable_seeds[i];
		bool is_selected = garden_screen.garden.active_seed_index == i;
		if ( is_selected ) {
			ncplane_set_base( option.panel, " ", 0, garden_screen.seeds_menu.layout.selected_color );
		} else {
			ncplane_set_base( option.panel, " ", 0 , garden_screen.seeds_menu.layout.background_color );
		}

		CellPosition label_pos = {
			.y = calculate_centered( option.rect.size.rows, 1 ),
			.x = calculate_centered( option.rect.size.cols, static_cast<int>( option.seed.name.length() ) ) 
		};
		ncplane_putstr_yx( option.panel, label_pos.y, label_pos.x, option.seed.name.c_str() );

	}

}

void init_garden_plot_menu( GardenScreen &garden_screen ){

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

void place_selected_pot_on_plot( Plot &plot, Player &player, size_t selected_pot_index ) {

	Pot &selected_pot = player.pots.at( selected_pot_index );

	plot.pot = selected_pot;
	plot.occupied = true;
	//remove pot from inventory
	player.pots.erase( player.pots.begin() + static_cast<int>( selected_pot_index  ));

}
