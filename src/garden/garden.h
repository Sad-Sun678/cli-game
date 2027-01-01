#pragma once

#include <ui/ui_types.h>
#include <sim/plants.h>
#include <optional>

struct Plot {
	CellPosition position;
	std::optional<Pot> pot;
	int index;
	bool occupied = false;
	bool selected;
	UiInteractable plot_button;
};
struct GardenLayout{
	Rect garden_rect = {
		.position = {3, 20},
		.size = {10, 20}
	};
};
struct Garden {
	std::vector<std::vector<Plot>> plots;
	ncplane *panel;
	GardenLayout layout;
	size_t active_seed_index = 0; 
	std::optional<Seed> active_seed;
};

const char *get_icon_from_lifecycle( Lifecycle lifecycle ) {

	switch ( lifecycle ) {

		case Lifecycle::seedling:
			return "S";

		case Lifecycle::vegitative:
			return "V";

		case Lifecycle::preflower:
			return "P";

		case Lifecycle::flowering:
			return "F";

		case Lifecycle::harvest:
			return "H";

	}

	return "?";

}

void draw_garden_icons( Garden &garden ) {

	for ( size_t i = 0; i < garden.plots.size(); i++ ) {

		for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

			const Plot &plot = garden.plots[i][j];
			const char *farm_plot_icon = ".";

			if ( plot.occupied ) {

				if ( plot.pot.value().plant.has_value() ) {
					farm_plot_icon = get_icon_from_lifecycle( plot.pot.value().plant.value().lifecycle );
				} else {
					farm_plot_icon = "U"; // U looks like an empty pot kinda
				}

			}

			int row = static_cast<int>( i );
			int col = static_cast<int>( j );

			ncplane_putstr_yx( garden.panel, row, col, farm_plot_icon );

		}

	}

}

void fill_garden_with_plots( int rows, int cols, Garden &garden ) {

	garden.plots.resize( rows, std::vector<Plot>( cols ) );
	for ( int i = 0; i < rows; ++i ) {

		for ( int j = 0; j < cols; ++j ) {

			garden.plots[i][j].position = {i, j};
			garden.plots[i][j].index = 0;
			garden.plots[i][j].occupied = false;
			garden.plots[i][j].selected = false;

		}

	}

}

void draw_x_at_selected_plot( Garden &garden ) {

	for ( size_t i = 0; i < garden.plots.size(); i++ ) {

		for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

			auto &plot = garden.plots[i][j];

			if ( plot.selected ) {
				ncplane_putstr_yx( garden.panel, static_cast<int>( i ), static_cast<int>( j ), "X" );
			}

		}

	}

}

void draw_garden_panel( Garden &garden ) {

	ncplane_erase( garden.panel );
	u_int64_t panel_color = static_cast<uint64_t>( BackgroundColor::green );
	ncplane_set_base( garden.panel, ".", 0, panel_color );
	draw_garden_icons( garden );
	draw_x_at_selected_plot( garden );

}

Plot& get_plot_at( Garden &garden, const CellPosition &cell_position ) {
	return garden.plots[cell_position.y][cell_position.x];
}

bool check_if_any_plots_selected( Garden &garden ) {

	for ( size_t i = 0; i < garden.plots.size(); i++ ) {

		for ( size_t j = 0; j < garden.plots[i].size(); j++ ) {

			if ( garden.plots[i][j].selected ) {
				return true;
			}

		}

	}

	return false;

}

void deselect_plot( Garden &garden, CellPosition selected_plot ) {
	garden.plots[selected_plot.y][selected_plot.x].selected = false;
}

void init_garden_panel( ncplane *screen, Garden &garden ) {

	int rows = static_cast<int>( garden.plots.size() );
	int cols = rows > 0 ? static_cast<int>( garden.plots[0].size() ) : 0;
	Rect garden_plane_rect = { .position = garden.layout.garden_rect.position, .size = { rows, cols } };
	ncplane *garden_plane = build_ncplane( garden_plane_rect, "garden", screen );
	garden.panel = garden_plane;

}

void grow_plant_if_occupied( Plot &plot ) {

	if ( plot.occupied ) {

		if ( plot.pot.value().plant.has_value() ) {

			Plant &plant = plot.pot.value().plant.value();
			Pot &pot = plot.pot.value();

			if ( plant.lifecycle != Lifecycle::harvest && !plant.dead ) {

				if ( !is_time_for_death_check( plant ) ){
					plant.ticks_since_last_death_check ++;
				} else {

					plant.ticks_since_last_death_check = 0;

					int growth_chance = static_cast<int>( calculate_growth_chance(plant, pot ) );

					bool did_plant_grow = false;

					if ( plant_grows_this_tick( growth_chance ) ) {
						did_plant_grow = true;
						grow_plant( plant );
					} 

					update_death_ticks( plant, growth_chance, did_plant_grow );

				}

			}

		}

	}

}

void grow_garden_plants( Garden &garden ) {

	for ( size_t i = 0; i < garden.plots.size(); ++i ) {

		for ( size_t j = 0; j < garden.plots[i].size(); ++j ) {
			grow_plant_if_occupied( garden.plots[i][j] );
		}

	}

};

void assign_data_to_plot( Plot &plot, Plant &plant, GrowthConditions &growth_conditions ) {

	//THIS FUNCTION NEEDS TO BE CALLED SAFELY. CHECK FOR PLOT.POT.HAS_VALUE(); PRIOR TO CALL.
	//Currntly only being used in tests.cpp as of 5 NOV 2026

	plot.pot.value().plant.value() = plant;
	// put soil in pot set true
	growth_conditions.soil_comp.in_pot = true;    
	plot.pot.value().conditions = growth_conditions;

}

Harvest harvest_plot( Plot &plot ) {

	Plant &plant = plot.pot.value().plant.value();
	Harvest harvest;
	harvest = harvest_plant( plant );
	// TODO split pot data assignment into function 
	plot.pot.value().conditions.soil_comp.in_pot = true; // temp set true, do not remove soil for testing right now soil refilling mechanics not in game yet
	plot.pot.value().occupied = false;
	plot.pot.value().plant.reset();
	
	return harvest;

}

bool is_plot_harvested( Plot &plot ) {

	if ( plot.pot.has_value() ) {

		if ( !plot.pot.value().plant.has_value() ) {
			return true;
		}

	}

	return false;

}

bool is_plot_harvestable( const Plot &plot ) {

	if ( plot.pot.has_value() ) {

		if ( plot.pot.value().plant.has_value() ) {

			const Plant &plant = plot.pot.value().plant.value();

			if ( plant.lifecycle == Lifecycle::harvest ) {

				if ( plot.occupied && plot.pot.value().conditions.soil_comp.in_pot ) {
					return true;
				}

			}

		}

	}

	return false;

}

bool plot_has_pot( Plot &plot ) {
	return plot.pot.has_value();
}

Garden init_garden( ncplane *screen ) {

	Garden garden;
	Size &garden_size = garden.layout.garden_rect.size;
	fill_garden_with_plots( garden_size.rows, garden_size.cols,garden );
	init_garden_panel( screen,garden );

	return garden;

}
