#pragma once
#include "ui/ui_types.h"
#include <notcurses/notcurses.h>
#include <sim/plants.h>
#include <string>
#include <vector>
struct GardenPlotInfoMenuLayout{
	CellPosition menu_anchor_pos = {3, 40};
};
struct GardenPlotInfoMenu{
	GardenPlotInfoMenuLayout layout = {};
	std::vector<ncplane*> planes = {};
	std::vector<UiInteractable> buttons = {};
	bool open = false;
	bool needs_rebuild = false;
	bool show_plant = false;
	bool show_pot = false;
};

std::string resolve_gender_to_string(const Gender &gender ) {
	std::string gender_text;

	switch ( gender ) {
		case( Gender::male ):{
			gender_text = "male";
			break;
		}
		case( Gender::female ):{
			gender_text = "female";
			break;
		}
	}
	return gender_text;
}
std::string resolve_dead_alive_to_string( const bool &dead ){
	if( dead ) {
		return "Dead";
	}
	return "Alive";
}
std::vector<std::string> get_display_fields_from_plant( const Plant &plant ) {

	std::string gender = resolve_gender_to_string( plant.gender );
	std::string lifecycle = get_lifecycle_stage( plant );
	std::string growth = float_to_string( plant.growth_progress );

	std::vector<std::string> text = {
		gender, lifecycle, growth
	};

	return text;

}
std::vector<std::string> get_display_fields_from_pot( const Pot &pot ) {

	const GrowthConditions &conditions = pot.conditions;

	std::string name = pot.name;
	std::string water_level = "Water Level " + float_to_string(pot.water_level);
	std::string soil_N = "Nitrogen " + std::to_string( conditions.soil_comp.N );
	std::string soil_P = "Phosphorus " + std::to_string( conditions.soil_comp.P );
	std::string soil_K = "Potassium " + std::to_string( conditions.soil_comp.K );
	
	std::vector<std::string> text = {
		name, water_level, soil_N, soil_P, soil_K
	};

	return text;

}
void draw_plot_info_display( GardenPlotInfoMenu &menu ){
	size_t count = 0;
	for( ncplane* &plane : menu.planes ) {
		ncplane_set_base( plane, " ", 0, static_cast<uint64_t>( BackgroundColor::orange ) );
		ncplane_putstr_yx( plane , 0, 0, menu.buttons.at( count ).label.c_str() );
		count ++;
	}
}
void tear_down_plot_info_menu( GardenPlotInfoMenu &plot_info_menu ) {

	if( !plot_info_menu.planes.empty() ) {
		size_t vec_size = plot_info_menu.planes.size();
		for( size_t i = 0; i < vec_size; i++ ) {
			ncplane_destroy( plot_info_menu.planes.at( i ) );
		}
		plot_info_menu.planes.clear();
		plot_info_menu.buttons.clear();
	}

}